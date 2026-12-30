// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QUrl>

namespace {

QStringList fullPaths(const QString &listed, const QString &root)
{
    QStringList full;
    const QDir dir(root);
    for (const QString &path : listed.split(QLatin1Char('\n')))
        full.append(QDir::cleanPath(dir.filePath(path)));
    return full;
}

} // namespace

// Menu label for the file-manager reveal action.
QString revealName()
{
#ifdef Q_OS_MACOS
    return QStringLiteral("Reveal in Finder");
#elif defined(Q_OS_WIN)
    return QStringLiteral("Show in Explorer");
#else
    return QStringLiteral("Show in File Manager");
#endif
}

#ifdef Q_OS_MACOS

// Finder selects each picked file, like open -R.
void revealPaths(const QStringList &paths)
{
    QProcess::startDetached(QStringLiteral("open"), QStringList(QStringLiteral("-R")) + paths);
}

#elif defined(Q_OS_WIN)

// Explorer selects one path, so a multi-selection reveals the first.
void revealPaths(const QStringList &paths)
{
    QProcess::startDetached(QStringLiteral("explorer.exe"),
                            {QStringLiteral("/select,") + QDir::toNativeSeparators(paths.first())});
}

#else

// The dbus-send invocation for the freedesktop file manager.
QStringList fileManagerArgs(const QStringList &uris)
{
    return {QStringLiteral("--session"), QStringLiteral("--dest=org.freedesktop.FileManager1"),
            QStringLiteral("--type=method_call"), QStringLiteral("/org/freedesktop/FileManager1"),
            QStringLiteral("org.freedesktop.FileManager1.ShowItems"),
            QStringLiteral("array:string:") + uris.join(QLatin1Char(':')), QString()};
}

// The freedesktop file manager shows each picked file; a desktop without it
// opens the folder of the first pick.
void revealPaths(const QStringList &paths)
{
    QStringList uris;
    for (const QString &path : paths)
        uris.append(QUrl::fromLocalFile(path).toString());
    if (QProcess::execute(QStringLiteral("dbus-send"), fileManagerArgs(uris)) == 0)
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(paths.first()).absolutePath()));
}

#endif

// Reveal the picked files in the desktop's file manager, selected like macOS open -R.
void revealListed(const QString &listed, const QString &root)
{
    const QStringList paths = fullPaths(listed, root);
    if (!paths.isEmpty())
        revealPaths(paths);
}
