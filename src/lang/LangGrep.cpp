// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>

namespace {

void addPat(QStringList *args, const QString &pat)
{
    if (!pat.isEmpty())
        *args << QStringLiteral("-e") << pat;
}

QStringList grepWorkArgs(const QStringList &names)
{
    QStringList args{QStringLiteral("grep"), QStringLiteral("-I"), QStringLiteral("-F"), QStringLiteral("-w"),
                     QStringLiteral("-l"), QStringLiteral("-z"), QStringLiteral("--untracked")};
    for (const QString &name : names)
        langAddGrep(&args, name);
    addPat(&args, QStringLiteral("define_method"));
    args << QStringLiteral("--") << QStringLiteral(".");
    langAddSkip(&args);
    return args;
}

QString rgBin()
{
    const QString dir = QCoreApplication::applicationDirPath();
    const QStringList spots{dir + QStringLiteral("/rg"), dir + QStringLiteral("/../Resources/rg")};
    for (const QString &path : spots) {
        if (QFileInfo(path).isExecutable())
            return path;
    }
    return {};
}

void addSkipGlob(QStringList *args)
{
    args->append(QStringLiteral("-g"));
    args->append(QStringLiteral("!.git/**"));
    for (const char *const *item = langSkipDirs(); *item; ++item) {
        args->append(QStringLiteral("-g"));
        args->append(QStringLiteral("!**/") + QLatin1String(*item) + QStringLiteral("/**"));
    }
}

QStringList rgWorkArgs(const QStringList &names)
{
    QStringList args{QStringLiteral("-l"), QStringLiteral("-0"), QStringLiteral("-F"), QStringLiteral("-w"),
                     QStringLiteral("--hidden"), QStringLiteral("--no-config"), QStringLiteral("--no-messages")};
    addSkipGlob(&args);
    for (const QString &name : names)
        langAddGrep(&args, name);
    addPat(&args, QStringLiteral("define_method"));
    args << QStringLiteral("--") << QStringLiteral(".");
    return args;
}

QString relPath(const QString &root, QString path)
{
    if (path.startsWith(QLatin1String("./")))
        path.remove(0, 2);
    if (QDir::isAbsolutePath(path))
        path = QDir(root).relativeFilePath(path);
    return path;
}

void takePaths(const QByteArray &raw, const QString &root, QStringList *paths)
{
    for (const QByteArray &part : raw.split('\0')) {
        if (part.isEmpty())
            continue;
        const QString path = relPath(root, QString::fromUtf8(part));
        if (!path.isEmpty())
            paths->append(path);
    }
}

bool gitWorkHits(const QString &root, const QStringList &names, QStringList *paths)
{
    QByteArray raw;
    const int code = gitBytes(root, grepWorkArgs(names), {}, &raw);
    if (code != 0 && code != 1)
        return false;
    takePaths(raw, root, paths);
    return true;
}

bool rgDone(QProcess *process)
{
    if (process->waitForStarted(5000) && process->waitForFinished(120000)
        && process->exitStatus() == QProcess::NormalExit) {
        const int code = process->exitCode();
        return code == 0 || code == 1;
    }
    process->kill();
    return false;
}

} // namespace

void langAddGrep(QStringList *args, const QString &name)
{
    addPat(args, name);
    addPat(args, langPredStem(name));
    const int cut = name.lastIndexOf(QLatin1String("::"));
    if (cut >= 0)
        addPat(args, name.mid(cut + 2));
}

bool rgHits(const QString &root, const QStringList &args, QStringList *paths)
{
    const QString bin = rgBin();
    if (bin.isEmpty() || root.isEmpty() || !paths)
        return false;
    QProcess process;
    process.setWorkingDirectory(root);
    process.start(bin, args);
    if (!rgDone(&process))
        return false;
    takePaths(process.readAllStandardOutput(), root, paths);
    return true;
}

bool workHits(const QString &root, const QStringList &names, QStringList *paths)
{
    if (root.isEmpty() || names.isEmpty() || !paths)
        return false;
    if (rgHits(root, rgWorkArgs(names), paths))
        return true;
    return gitWorkHits(root, names, paths);
}
