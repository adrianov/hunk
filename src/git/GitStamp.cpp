// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include <QDir>
#include <QFileInfo>

namespace {

QString baseCommit(const QString &root, const QString &baseRef, const QString &headRef, const GitFacts *facts)
{
    const QString base = baseRef.trimmed();
    const QString head = headRef.trimmed().isEmpty() ? QStringLiteral("HEAD") : headRef.trimmed();
    if (base.isEmpty() || isBranchPoint(root, head, base, facts))
        return branchPoint(root, head, facts);
    const GitCmd rev = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--verify"), QStringLiteral("--quiet"), base});
    return rev.code == 0 ? rev.out.trimmed() : QString();
}

void takeIgnored(QStringList *dirs, const QString &root, QString row)
{
    if (!row.endsWith(QLatin1Char('/')))
        return;
    row.chop(1);
    dirs->append(QDir::cleanPath(QDir(root).absoluteFilePath(row)));
}

QString joinStamp(const QString &head, const QString &base, const QString &status, const QString &root)
{
    return head + QLatin1Char('\n') + base + QLatin1Char('\n') + status + QLatin1Char('\n') + mainStamp(root)
        + QLatin1Char('\n') + refState(root);
}

QStringList listFresh(const QString &root)
{
    const GitCmd listed = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-o"), QStringLiteral("--exclude-standard"),
                                        QStringLiteral("-z")});
    if (listed.code != 0)
        return {};
    QStringList paths;
    for (const QString &path : listed.out.split(QChar(u'\0'), Qt::SkipEmptyParts)) {
        if (!path.endsWith(QLatin1Char('/')))
            paths << path;
    }
    return paths;
}

QString freshStamp(const QString &root, const QStringList &paths)
{
    QString stamp;
    for (const QString &path : paths) {
        const QFileInfo info(QDir(root).filePath(path));
        stamp += path + QLatin1Char(' ') + QString::number(info.lastModified().toMSecsSinceEpoch()) + QLatin1Char('\n');
    }
    return stamp;
}

QString workStamp(const QString &root, const QString &baseRef, const QString &headRef, const QStringList &fresh,
                  QString *status, const GitFacts *facts)
{
    const GitCmd head = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("HEAD")});
    const GitCmd listed = runGit(root, {QStringLiteral("status"), QStringLiteral("--porcelain"), QStringLiteral("-uno")});
    if (head.code != 0 || listed.code != 0)
        return {};
    if (status)
        *status = listed.out;
    return joinStamp(head.out.trimmed(), baseCommit(root, baseRef, headRef, facts), listed.out + freshStamp(root, fresh),
                     root);
}
} // namespace

QStringList ignoredDirs(const QString &root)
{
    QStringList dirs;
    const GitCmd listed = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-o"), QStringLiteral("-i"),
                                        QStringLiteral("--directory"), QStringLiteral("--exclude-standard"),
                                        QStringLiteral("-z")});
    if (listed.code != 0)
        return dirs;
    for (QString row : listed.out.split(QChar(u'\0'), Qt::SkipEmptyParts))
        takeIgnored(&dirs, root, row);
    return dirs;
}

// The field still shows the last loaded ref. A rename drops that ref, so keep the checkout name.
QString followedHead(const GitResult &result, const QString &headRef, bool follow)
{
    const QString asked = headRef.trimmed();
    if (!follow || asked.isEmpty() || asked == result.branch)
        return asked;
    const GitCmd known = runGit(result.root, {QStringLiteral("rev-parse"), QStringLiteral("--verify"),
                                               QStringLiteral("--quiet"), asked});
    return known.code == 0 ? asked : result.branch;
}

QString stampKey(DiffMode mode, const QString &baseRef, const QString &headRef, const QString &disk)
{
    return QString::number(static_cast<int>(mode)) + QLatin1Char('\n') + baseRef + QLatin1Char('\n') + headRef
        + QLatin1Char('\n') + disk;
}

bool reuseDiff(GitResult &result, DiffMode mode, const QString &baseRef, const QString &headRef, const QString &previous,
               bool quiet, bool follow, const GitFacts *facts)
{
    result.headRef = followedHead(result, headRef, follow);
    result.untracked = listFresh(result.root);
    QString status;
    result.diskStamp = workStamp(result.root, baseRef, result.headRef, result.untracked, &status, facts);
    result.workStatus = status;
    result.stamp = stampKey(mode, baseRef.trimmed(), result.headRef.trimmed(), result.diskStamp);
    if (!quiet)
        return false;
    if (result.diskStamp.isEmpty())
        return true;
    return !previous.isEmpty() && result.stamp == previous;
}
