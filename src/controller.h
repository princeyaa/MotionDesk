#pragma once
#include <QJsonObject>
#include <QQmlEngine>
#include <QQuickView>
#include <QSettings>
#include <QTimer>
#include <memory>
#include <vector>

class Controller : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList library READ library NOTIFY libraryChanged)
    Q_PROPERTY(QVariantList displays READ displays NOTIFY displaysChanged)
    Q_PROPERTY(bool login READ login WRITE setLogin NOTIFY preferencesChanged)
    Q_PROPERTY(bool battery MEMBER battery NOTIFY preferencesChanged)
    Q_PROPERTY(bool fullscreen MEMBER fullscreen NOTIFY preferencesChanged)
    Q_PROPERTY(bool manual MEMBER manual NOTIFY preferencesChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(bool active READ active NOTIFY stateChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(int layout READ layout NOTIFY stateChanged)
    Q_PROPERTY(bool trayAvailable MEMBER trayAvailable CONSTANT)
public:
    Controller(bool testing, bool tray);
    ~Controller();
    QVariantList library() const;
    QVariantList displays() const;
    bool login() const { return loginRequested; }
    void setLogin(bool value);
    bool paused() const { return stopped; }
    bool active() const { return !outputs.empty(); }
    QString message() const { return notice; }
    int layout() const { return current["mode"].toInt(); }
    void restore();
    void show();
    void toggle();
    bool probe(const QUrl &url, bool native);
    bool probeReady() const;
    QQuickView *editor() { return panel.get(); }
    Q_INVOKABLE void importFiles(const QList<QUrl> &urls);
    Q_INVOKABLE void removeFile(const QUrl &url);
    Q_INVOKABLE void apply(const QUrl &url, int index, int mode, bool fit);
    Q_INVOKABLE QVariantMap selected(int index) const;
    Q_INVOKABLE void clear();
    Q_INVOKABLE void dismiss() { report({}); }
signals:
    void libraryChanged();
    void displaysChanged();
    void preferencesChanged();
    void stateChanged();
    void messageChanged();
private:
    struct Output;
    bool render(const QJsonObject &plan, bool restoring, bool native = true);
    void updatePlayback();
    void report(const QString &text);
    void observe(QScreen *screen);
    void save();
    bool test, trayAvailable, loginRequested = true;
    bool stopped = false, manual = false, battery = true, fullscreen = true;
    QString notice;
    QSettings settings;
    QJsonObject current;
    QStringList paths;
    QQmlEngine engine;
    QTimer poll, reconfigure;
    std::unique_ptr<QQuickView> panel;
    std::vector<std::unique_ptr<Output>> outputs;
};
