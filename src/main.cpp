#include "controller.h"
#include "platform.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenu>
#include <QQuickItem>
#include <QQuickStyle>
#include <QScreen>
#include <QStandardPaths>
#include <QSystemTrayIcon>

static int smoke(QApplication &app, const QStringList &args)
{
    Controller desk(true,false);
    desk.show();
    if (desk.editor()->status()!=QQuickView::Ready) return 1;
    QQuickView scene;
    scene.setInitialProperties({{"itemData", desk.library().at(1)}});
    scene.setSource(QUrl("qrc:/qml/Scene.qml"));
    if (scene.status()!=QQuickView::Ready) return 2;
    scene.resize(480,270);
    scene.show();
    const int sample = args.indexOf("--sample");
    if (sample > 0) {
        const auto url = QUrl::fromLocalFile(QFileInfo(args.value(sample+1)).absoluteFilePath());
        desk.importFiles({url});
        if (!desk.probe(url,false)) return 4;
    }
    QTimer::singleShot(2000,&app,[&] {
        auto frame = desk.editor()->grabWindow();
        if (args.contains("--capture")) frame.save("motiondesk.png");
        bool ready = desk.editor()->rootObject()->property("ready").toBool();
        app.exit(!frame.isNull() && ready && scene.rootObject()->property("ready").toBool()
            && (sample < 0 || desk.probeReady()) ? 0 : 3);
    });
    return app.exec();
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("MotionDesk");
    app.setOrganizationName("MotionDesk");
    app.setApplicationVersion("0.1.0");
    app.setWindowIcon(QIcon(":/assets/mark.svg"));
    app.setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle("Basic");
    const auto args = app.arguments();
    if (args.contains("--smoke-test")) return smoke(app,args);
    if (args.contains("--desktop-test")) {
        Controller probe(true,false);
        int sample = args.indexOf("--sample");
        auto url = sample < 0 ? QUrl("qrc:/assets/Ember.jpg")
            : QUrl::fromLocalFile(QFileInfo(args.value(sample+1)).absoluteFilePath());
        if (!probe.probe(url,true)) return 4;
        QTimer::singleShot(4000,&probe,&Controller::toggle);
        QTimer::singleShot(7500,&probe,&Controller::toggle);
        QTimer::singleShot(10000,&app,[&] {
            app.exit(probe.probeReady() && !probe.paused() ? 0 : 5);
        });
        return app.exec();
    }

    const bool background = args.contains("--background");
    const auto id = QCryptographicHash::hash(QDir::homePath().toUtf8(),QCryptographicHash::Sha256).toHex();
    const QString socket = "MotionDesk-" + id.left(16);
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalSocket peer;
    peer.connectToServer(socket);
    if (peer.waitForConnected(500)) {
        if (!background) {
            peer.write("show");
            peer.waitForBytesWritten(500);
        }
        return 0;
    }
    if (!server.listen(socket)) {
        if (server.serverError()!=QAbstractSocket::AddressInUseError) return 1;
        QLocalServer::removeServer(socket);
        if (!server.listen(socket)) return 1;
    }

    const bool hasTray = QSystemTrayIcon::isSystemTrayAvailable();
    Controller desk(false,hasTray);
    QObject::connect(&server,&QLocalServer::newConnection,&desk,[&] {
        while (auto s = server.nextPendingConnection()) {
            QObject::connect(s,&QLocalSocket::disconnected,s,&QObject::deleteLater);
            auto receive = [s,&desk] {
                if (s->read(4)=="show") desk.show();
                s->disconnectFromServer();
            };
            if (s->bytesAvailable()) receive();
            else QObject::connect(s,&QLocalSocket::readyRead,&desk,receive);
        }
    });
    QSystemTrayIcon tray(app.windowIcon());
    QMenu menu;
    menu.addAction("Open MotionDesk",&desk,&Controller::show);
    auto pause = menu.addAction("Pause motion",&desk,&Controller::toggle);
    pause->setCheckable(true);
    QObject::connect(&desk,&Controller::preferencesChanged,&desk,[&] {
        pause->setChecked(desk.property("manual").toBool());
    });
    menu.addAction("Restore original desktop",&desk,&Controller::clear);
    menu.addSeparator();
    menu.addAction("Quit",&app,&QApplication::quit);
    tray.setContextMenu(&menu);
    tray.setToolTip("MotionDesk");
    QObject::connect(&tray,&QSystemTrayIcon::activated,&desk,[&](auto reason) {
        if (reason==QSystemTrayIcon::Trigger || reason==QSystemTrayIcon::DoubleClick) desk.show();
    });
    if (hasTray) tray.show();
    desk.restore();
    if (!background || !hasTray || !desk.active()) desk.show();
    return app.exec();
}
