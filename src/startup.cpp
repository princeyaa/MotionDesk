#include "startup.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <utility>

namespace startup {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

#ifdef Q_OS_WIN
const QString runKey = QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
const QString entry = QStringLiteral("MotionDesk");

QString command()
{
    return QStringLiteral("\"%1\" --background")
        .arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
}
#else
QString loginFile()
{
#ifdef Q_OS_MACOS
    return QDir::homePath() + QStringLiteral("/Library/LaunchAgents/io.github.princeyaa.MotionDesk.plist");
#else
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/autostart/io.github.princeyaa.MotionDesk.desktop");
#endif
}

QByteArray loginContents()
{
    QString path = QCoreApplication::applicationFilePath();
    for (const auto ch : std::as_const(path)) {
        if (ch.category() == QChar::Other_Control)
            return {};
    }
#ifdef Q_OS_MACOS
    return QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
        "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
        "<plist version=\"1.0\"><dict>\n"
        "<key>Label</key><string>io.github.princeyaa.MotionDesk</string>\n"
        "<key>ProgramArguments</key><array><string>%1</string><string>--background</string></array>\n"
        "<key>LimitLoadToSessionType</key><string>Aqua</string>\n"
        "<key>RunAtLoad</key><true/>\n"
        "</dict></plist>\n").arg(path.toHtmlEscaped()).toUtf8();
#else
    // Exec is parsed twice. Escape quoted arguments first, then desktop-entry strings.
    if (path.contains(u'='))
        return {};
    for (const QChar ch : {u'\\', u'"', u'`', u'$'})
        path.replace(ch, QString(u'\\') + ch);
    path.replace(u'\\', QStringLiteral("\\\\"));
    path.replace(u'%', QStringLiteral("%%"));
    return QStringLiteral(
        "[Desktop Entry]\nType=Application\nName=MotionDesk\n"
        "Exec=\"%1\" --background\nTerminal=false\n").arg(path).toUtf8();
#endif
}
#endif

} // namespace

bool enabled()
{
#ifdef Q_OS_WIN
    QSettings settings(runKey, QSettings::NativeFormat);
    return settings.value(entry).toString().compare(command(), Qt::CaseInsensitive) == 0;
#else
    QFile file(loginFile());
    const auto expected = loginContents();
    return !expected.isEmpty() && file.open(QIODevice::ReadOnly)
        && file.read(expected.size() + 1) == expected;
#endif
}

bool setEnabled(bool enable, QString *error)
{
    if (error)
        error->clear();
#ifdef Q_OS_WIN
    QSettings settings(runKey, QSettings::NativeFormat);
    if (enable) {
        if (command().size() > 260)
            return fail(error, QStringLiteral("Move MotionDesk to a shorter path to start at sign-in."));
        settings.setValue(entry, command());
    } else {
        settings.remove(entry);
    }
    settings.sync();
    if (settings.status() != QSettings::NoError)
        return fail(error, QStringLiteral("Could not update the current user's startup settings."));
#else
    const QString path = loginFile();
    if (!enable) {
        QFile file(path);
        if (file.exists() && !file.remove())
            return fail(error, file.errorString());
        return true;
    }
    const auto contents = loginContents();
    if (contents.isEmpty())
        return fail(error, QStringLiteral("This location is incompatible with login items. Move MotionDesk and retry."));
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return fail(error, QStringLiteral("Cannot create the login items directory."));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size() || !file.commit())
        return fail(error, file.errorString());
#endif
    return true;
}

} // namespace startup
