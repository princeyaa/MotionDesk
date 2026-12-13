#include "controller.h"
#include "core.h"
#include "platform.h"
#include "startup.h"

#include <QApplication>
#include <QImageReader>
#include <QJsonDocument>
#include <QMediaPlayer>
#include <QMovie>
#include <QQmlContext>
#include <QQuickItem>
#include <QScreen>
#include <QVideoFrame>
#include <QVideoSink>

namespace {
QList<QRect> rectangles()
{
    QList<QRect> result;
    for (auto screen : QGuiApplication::screens()) {
        auto rect = screen->geometry();
#ifdef Q_OS_WIN
        rect.setSize(rect.size() * screen->devicePixelRatio());
#endif
        result << rect;
    }
    return result;
}

QString key(QScreen *s)
{
    const QString serial = s->serialNumber();
    if (!serial.isEmpty() && serial != "0") {
        for (auto other : QGuiApplication::screens())
            if (s != other && other->serialNumber() == serial) return s->name();
        return s->manufacturer() + "/" + s->model() + "/" + serial;
    }
    return s->name();
}

QVariantMap media(const QUrl &url)
{
    const auto kind = core::kind(url);
    const bool builtin = url.scheme() == "qrc";
    const auto path = builtin ? ":" + url.path() : url.toLocalFile();
    const auto label = QFileInfo(path).completeBaseName();
    QSize size;
    if (kind != core::Video) {
        QImageReader reader(path);
        size = reader.size();
        if (reader.transformation().testFlag(QImageIOHandler::TransformationRotate90))
            size.transpose();
    }
    return {{"url", url}, {"title", label}, {"kind", int(kind)}, {"builtin", builtin},
            {"pixels", size}, {"snow", builtin && label == "Solstice"}};
}
}

// A shared source owns the clock. Each sink keeps at most the latest shared frame.
struct Playback : QObject {
    QMediaPlayer *player = nullptr;
    QMovie *movie = nullptr;
    QVideoSink frames;
    void feed(QVideoSink *sink)
    {
        connect(&frames, &QVideoSink::videoFrameChanged, sink, &QVideoSink::setVideoFrame);
    }
    void pause(bool value)
    {
        if (player) {
            if (value) player->pause();
            else player->play();
        }
        if (movie) movie->setPaused(value);
    }
};

struct Controller::Output {
    std::shared_ptr<Playback> playback;
    std::unique_ptr<QQuickView> view;
    bool animated = false;
};

Controller::Controller(bool testing, bool tray) : test(testing), trayAvailable(tray)
{
    engine.rootContext()->setContextProperty("desk", this);
    connect(&engine, &QQmlEngine::quit, qApp, &QCoreApplication::quit);
    if (!test) {
        current = QJsonDocument::fromJson(settings.value("plan").toByteArray()).object();
        paths = settings.value("library").toStringList();
        battery = settings.value("battery",true).toBool();
        fullscreen = settings.value("fullscreen",true).toBool();
        loginRequested = settings.value("login",true).toBool();
    }
    connect(this, &Controller::preferencesChanged, this, [this] {
        save();
        updatePlayback();
    });
    poll.setInterval(2500);
    connect(&poll, &QTimer::timeout, this, [this] {
        for (const auto &o : outputs) {
            if (!platform::isAttached(o->view.get())) {
                reconfigure.start();
                return;
            }
        }
        updatePlayback();
    });
    reconfigure.setSingleShot(true);
    reconfigure.setInterval(700);
    connect(&reconfigure, &QTimer::timeout, this, [this] {
        emit displaysChanged();
        if (!current.isEmpty()) restore();
    });
    for (auto s : QGuiApplication::screens()) observe(s);
    connect(qApp, &QGuiApplication::screenAdded, this, [this](QScreen *s) {
        observe(s);
        reconfigure.start();
    });
    connect(qApp, &QGuiApplication::screenRemoved, this, [this] {
        outputs.clear();
        reconfigure.start();
    });
}

Controller::~Controller() = default;

void Controller::observe(QScreen *screen)
{
    auto refresh = [this] { reconfigure.start(); };
    connect(screen, &QScreen::geometryChanged, this, refresh);
    connect(screen, &QScreen::logicalDotsPerInchChanged, this, refresh);
}

void Controller::show()
{
    if (!panel) {
        panel = std::make_unique<QQuickView>(&engine, nullptr);
        panel->setTitle("MotionDesk");
        panel->setColor(QColor("#10151e"));
        panel->setMinimumSize({780,570});
        panel->setResizeMode(QQuickView::SizeRootObjectToView);
        panel->setSource(QUrl("qrc:/qml/Main.qml"));
        connect(panel.get(), &QWindow::visibleChanged, this, [this](bool visible) {
            if (visible || test) return;
            QTimer::singleShot(0, this, [this] {
                if (!panel || panel->isVisible()) return;
                panel.reset();
                engine.trimComponentCache();
                if (!trayAvailable || !active()) qApp->quit();
            });
        });
    }
    panel->showNormal();
    panel->raise();
    panel->requestActivate();
}

void Controller::report(const QString &text)
{
    notice = text;
    emit messageChanged();
    if (!text.isEmpty()) qWarning().noquote() << text;
}

void Controller::save()
{
    if (test) return;
    settings.setValue("library", paths);
    settings.setValue("plan", QJsonDocument(current).toJson(QJsonDocument::Compact));
    settings.setValue("battery", battery);
    settings.setValue("fullscreen", fullscreen);
    settings.setValue("login", loginRequested);
    settings.sync();
    if (settings.status()!=QSettings::NoError) report("Could not save settings for the next session.");
}

void Controller::setLogin(bool value)
{
    QString error;
    if (!test && (!value || active()) && !startup::setEnabled(value, &error)) {
        report(error);
        emit preferencesChanged();
        return;
    }
    loginRequested = value;
    emit preferencesChanged();
}

QVariantList Controller::library() const
{
    QVariantList list;
    for (const auto &path : paths) list << media(QUrl::fromLocalFile(path));
    for (QString name : {"Ember","Solstice","Tide","Petal"})
        list << media(QUrl("qrc:/assets/" + name + ".jpg"));
    return list;
}

QVariantList Controller::displays() const
{
    QVariantList list;
    const auto canvas = core::bounds(rectangles());
    int i = 0;
    for (auto s : QGuiApplication::screens()) {
        auto pixels = s->size() * s->devicePixelRatio();
        auto label = QString("Display %1").arg(++i);
        if (!s->model().isEmpty()) label += "   " + s->model();
        list << QVariantMap{{"title",label}, {"pixels", pixels}, {"canvas",canvas.size()},
                            {"refresh",qRound(s->refreshRate())}};
    }
    return list;
}

void Controller::importFiles(const QList<QUrl> &urls)
{
    dismiss();
    int skipped = 0;
    for (const auto &url : urls) {
        const auto kind = core::kind(url);
        const auto path = url.toLocalFile();
        if (!url.isLocalFile() || kind == core::Invalid || !QFileInfo(path).isFile()
            || (kind != core::Video && !QImageReader(path).canRead())) {
            ++skipped;
            continue;
        }
        paths.removeAll(path);
        paths.prepend(path);
    }
    paths = paths.mid(0, 100);
    save();
    emit libraryChanged();
    if (skipped) report(QString("Skipped %1 unavailable or unsupported file(s).").arg(skipped));
}

void Controller::removeFile(const QUrl &url)
{
    paths.removeAll(url.toLocalFile());
    save();
    emit libraryChanged();
}

QVariantMap Controller::selected(int index) const
{
    auto screen = QGuiApplication::screens().value(index);
    if (!screen) return {};
    const auto entry = core::assignment(current, key(screen));
    const auto url = QUrl(entry["url"].toString());
    if (core::kind(url)==core::Invalid) return {};
    QVariantMap value = media(url);
    value["fit"] = entry["fit"].toBool();
    return value;
}

void Controller::clear()
{
    poll.stop();
    outputs.clear();
    current = {};
    dismiss();
    if (!test) {
        QString error;
        if (!startup::setEnabled(false, &error)) report(error);
    }
    save();
    emit stateChanged();
}

void Controller::toggle()
{
    manual = !manual;
    emit preferencesChanged();
}

void Controller::updatePlayback()
{
    bool animated = false;
    for (const auto &o : outputs) animated |= o->animated;
    const bool next = core::shouldPause(manual, battery, animated && battery && platform::onBattery(),
                                      fullscreen, animated && fullscreen && platform::fullscreenActive());
    if (stopped == next) return;
    stopped = next;
    QSet<Playback*> handled;
    for (const auto &o : outputs) {
        if (o->playback && !handled.contains(o->playback.get())) {
            o->playback->pause(next);
            handled.insert(o->playback.get());
        }
        o->view->rootObject()->setProperty("running", !next);
    }
    emit stateChanged();
}

void Controller::apply(const QUrl &url, int index, int mode, bool fit)
{
    auto screen = QGuiApplication::screens().value(index);
    if (test || !screen || mode < 0 || mode > 2 || core::kind(url)==core::Invalid) return;
    dismiss();
    auto next = core::plan(current,mode,key(screen),url,fit);
    if (!render(next, false)) return;
    current = next;
    save();
    emit stateChanged();
    if (loginRequested && !startup::enabled()) setLogin(true);
}

void Controller::restore()
{
    if (!test && !current.isEmpty()) render(current,true);
}

bool Controller::probe(const QUrl &url, bool native)
{
    if (!test || !qApp->primaryScreen()) return false;
    battery = fullscreen = false;
    return render(core::plan({},core::Individual,key(qApp->primaryScreen()),url,false),false,native);
}

bool Controller::probeReady() const
{
    if (!active() || !notice.isEmpty()) return false;
    auto view = outputs.front()->view.get();
    return view->isExposed() && view->rootObject()->property("ready").toBool()
        && (!view->property("nativeProbe").toBool() || platform::isAttached(view));
}

bool Controller::render(const QJsonObject &plan, bool restoring, bool native)
{
    std::vector<std::unique_ptr<Output>> next;
    QHash<QUrl,std::shared_ptr<Playback>> sources;
    const auto rects = rectangles();
    const bool span = plan["mode"].toInt() == core::Span;
    int index = -1;
    for (auto screen : QGuiApplication::screens()) {
        const QRect rect = rects.at(++index);
        const auto entry = core::assignment(plan,key(screen));
        if (entry.isEmpty()) continue;
        const QUrl url(entry["url"].toString());
        const auto type = core::kind(url);
        if (type == core::Invalid || (url.isLocalFile() && !QFileInfo(url.toLocalFile()).isFile())) {
            report("A wallpaper file is missing. Choose another file.");
            if (restoring || plan["mode"].toInt() == core::Individual) continue;
            return false;
        }
        auto output = std::make_unique<Output>();
        auto &view = output->view;
        view = std::make_unique<QQuickView>(&engine,nullptr);
        view->setScreen(screen);
        view->setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowTransparentForInput
                       | Qt::WindowDoesNotAcceptFocus | Qt::Tool);
        view->setGeometry(screen->geometry());
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setColor(Qt::black);
        const QRect canvas = span ? core::bounds(rects) : rect;
        auto info = media(url);
        view->setInitialProperties({{"itemData",info}, {"fit",entry["fit"].toBool()},
            {"viewport", core::viewport(rect,canvas)}, {"running", !stopped},
            {"target", span ? canvas.size() : screen->size()*screen->devicePixelRatio()}});
        view->setSource(QUrl("qrc:/qml/Scene.qml"));
        if (view->status()!=QQuickView::Ready) {
            report("Cannot create the wallpaper renderer.");
            return false;
        }
        output->animated = type != core::Photo || info["snow"].toBool();
        if (type != core::Photo) {
            auto sink = view->rootObject()->property("sink").value<QVideoSink*>();
            if (!sink) { report("The video surface is unavailable."); return false; }
            auto &stream = sources[url];
            if (!stream) {
                stream = std::make_shared<Playback>();
                auto p = stream.get();
                if (type == core::Video) {
                    p->player = new QMediaPlayer(p);
                    p->player->setVideoSink(&p->frames);
                    p->player->setLoops(QMediaPlayer::Infinite);
                    connect(p->player,&QMediaPlayer::errorOccurred,p,[this](auto, const QString &why) {
                        report("Video playback failed. " + why);
                    });
                    p->player->setSource(url);
                } else {
                    p->movie = new QMovie(url.toLocalFile(), {}, p);
                    p->movie->setCacheMode(QMovie::CacheNone);
                    connect(p->movie, &QMovie::frameChanged, p, [p] {
                        p->frames.setVideoFrame(QVideoFrame(p->movie->currentImage()));
                    });
                    connect(p->movie, &QMovie::finished, p, [p] {
                        if (p->movie->isValid()) p->movie->start();
                    }, Qt::QueuedConnection);
                }
            }
            stream->feed(sink);
            output->playback = stream;
        }
        QString error;
        if (!native && test) {
            view->resize(480,270);
            view->show();
        } else if (!platform::attach(view.get(),screen,&error)) {
            report(error);
            return false;
        }
        if (test) view->setProperty("nativeProbe",native);
        next.push_back(std::move(output));
    }
    outputs.swap(next);
    // Start even a paused source long enough to display its first frame.
    for (const auto &source : sources) {
        auto p = source.get();
        if (p->movie) p->movie->start();
        if (p->player) p->player->play();
    }
    stopped = false;
    for (auto &o : outputs) o->view->rootObject()->setProperty("running",true);
    updatePlayback();
    if (active() && !test) poll.start();
    else poll.stop();
    emit stateChanged();
    return active();
}

