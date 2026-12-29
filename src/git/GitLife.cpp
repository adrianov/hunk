// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitLife.hpp"

#include "GitDetail.hpp"
#include "GitLifeWalk.hpp"

#include <QDir>
#include <QFileInfo>
#include <QHash>

namespace {

struct LifeCache {
    QString key;
    QHash<QString, FileLife> right;
    QHash<QString, FileLife> left;
    QSet<QString> dirty;
    QString who;
};

LifeCache g_cache;

QString userName(const QString &root)
{
    return runGit(root, {QStringLiteral("config"), QStringLiteral("user.name")}).out.trimmed();
}

bool priorFile(const FileDiff &file, const QSet<QString> &prior)
{
    return prior.contains(file.path()) || prior.contains(file.oldPath);
}

bool leftLife(const FileDiff &file, const QSet<QString> &prior)
{
    return file.removed || priorFile(file, prior);
}

QString logPath(const FileDiff &file, bool prior)
{
    if ((file.removed || prior) && !file.oldPath.isEmpty() && file.oldPath != QLatin1String("/dev/null"))
        return file.oldPath;
    return file.path();
}

bool liveSide(const FileDiff &file, const QString &rightRev, bool prior)
{
    return !file.removed && !prior && (rightRev.isEmpty() || rightRev == QLatin1String(":"));
}

qint64 diskTime(const FileDiff &file, const QString &root)
{
    if (file.modified > 0)
        return file.modified;
    const QFileInfo info(QDir(root).filePath(file.path()));
    return info.exists() ? info.lastModified().toMSecsSinceEpoch() : 0;
}

FileLife diskLife(qint64 when, const QString &who)
{
    return {who, when, who, when};
}

QHash<QString, QString> histPaths(const QList<FileDiff> &files, const QSet<QString> &prior, bool wantLeft)
{
    QHash<QString, QString> hist;
    for (const FileDiff &file : files) {
        if (leftLife(file, prior) == wantLeft)
            hist.insert(file.path(), logPath(file, wantLeft));
    }
    return hist;
}

FileLife lifeOf(const FileDiff &file, const QHash<QString, FileLife> &walked, const QString &root, const QString &who,
                const QSet<QString> &dirty, const QString &rightRev, bool prior)
{
    FileLife life = walked.value(file.path());
    const qint64 disk = diskTime(file, root);
    if (life.createdAt <= 0)
        return diskLife(disk, who);
    if (liveSide(file, rightRev, prior) && dirty.contains(file.path()) && disk > 0) {
        life.editedBy = who;
        life.editedAt = disk;
    }
    return life;
}

QString cacheKey(const QString &root, const QString &leftRev, const QString &rightRev, const QString &stamp)
{
    return root + QLatin1Char('\n') + leftRev + QLatin1Char('\n') + rightRev + QLatin1Char('\n') + stamp;
}

bool cacheHas(const DiffDoc &doc, const QSet<QString> &prior)
{
    for (const FileDiff &file : doc.files) {
        if (file.added)
            continue;
        const QHash<QString, FileLife> &walked = leftLife(file, prior) ? g_cache.left : g_cache.right;
        if (!walked.contains(file.path()))
            return false;
    }
    return true;
}

void applyLife(DiffDoc *doc, const QString &root, const QString &rightRev, const QSet<QString> &prior,
               const QHash<QString, FileLife> &right, const QHash<QString, FileLife> &left, const QSet<QString> &dirty,
               const QString &who)
{
    for (FileDiff &file : doc->files) {
        const bool old = leftLife(file, prior);
        storeLife(&file, lifeOf(file, old ? left : right, root, who, dirty, rightRev, old));
    }
}

QStringList freshPaths(const QString &root, const QString &rightRev)
{
    if (!rightRev.isEmpty())
        return {};
    const GitCmd listed = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-o"),
                                        QStringLiteral("--exclude-standard"), QStringLiteral("-z")});
    return listed.out.split(QChar(u'\0'), Qt::SkipEmptyParts);
}

bool needDirty(const QString &rightRev, const QSet<QString> &dirty)
{
    return dirty.isEmpty() && (rightRev.isEmpty() || rightRev == QLatin1String(":"));
}

QSet<QString> loadDirty(const QString &root, const QString &rightRev, const QSet<QString> &dirty)
{
    if (!needDirty(rightRev, dirty))
        return dirty;
    const GitCmd status = runGit(root, {QStringLiteral("status"), QStringLiteral("--porcelain"), QStringLiteral("-uno")});
    return lifeDirty(status.out, freshPaths(root, rightRev), rightRev == QLatin1String(":"));
}

bool takeCache(DiffDoc *doc, const QString &root, const QString &leftRev, const QString &rightRev,
               const QSet<QString> &prior, const QString &stamp)
{
    if (stamp.isEmpty() || g_cache.key != cacheKey(root, leftRev, rightRev, stamp) || !cacheHas(*doc, prior))
        return false;
    applyLife(doc, root, rightRev, prior, g_cache.right, g_cache.left, g_cache.dirty, g_cache.who);
    return true;
}

QString walkHead(const QString &rev)
{
    return rev.isEmpty() ? QStringLiteral("HEAD") : rev;
}

QString walkRight(const QString &rightRev)
{
    if (rightRev.isEmpty() || rightRev == QLatin1String(":"))
        return QStringLiteral("HEAD");
    return rightRev;
}

void fillWalk(DiffDoc *doc, const QString &root, const QString &leftRev, const QString &rightRev,
              const QSet<QString> &prior, const QString &stamp, const QSet<QString> &dirty)
{
    const QString who = userName(root);
    const QSet<QString> changed = stamp.isEmpty() ? loadDirty(root, rightRev, dirty) : dirty;
    const QHash<QString, FileLife> rightWalk = walkLife(root, walkRight(rightRev), histPaths(doc->files, prior, false));
    const QString left = walkHead(leftRev);
    const QHash<QString, FileLife> leftWalk = left == walkRight(rightRev)
        ? rightWalk
        : walkLife(root, left, histPaths(doc->files, prior, true));
    applyLife(doc, root, rightRev, prior, rightWalk, leftWalk, changed, who);
    if (!stamp.isEmpty())
        g_cache = LifeCache{cacheKey(root, leftRev, rightRev, stamp), rightWalk, leftWalk, changed, who};
}

} // namespace

QSet<QString> lifeDirty(const QString &status, const QStringList &fresh, bool staged)
{
    const QStringList dirty = dirtyPaths(status, fresh, staged);
    return QSet<QString>(dirty.begin(), dirty.end());
}

void fillLife(DiffDoc *doc, const QString &root, const QString &leftRev, const QString &rightRev,
              const QSet<QString> &prior, const QString &stamp, const QSet<QString> &dirty)
{
    if (!doc || root.isEmpty())
        return;
    if (!takeCache(doc, root, leftRev, rightRev, prior, stamp))
        fillWalk(doc, root, leftRev, rightRev, prior, stamp, dirty);
}
