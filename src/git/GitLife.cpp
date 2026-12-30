// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitLife.hpp"

#include "GitDetail.hpp"
#include "GitLifeWalk.hpp"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QMutex>

namespace {

struct LifeCache {
    QString key;
    QHash<QString, FileLife> right;
    QHash<QString, FileLife> left;
};

QMutex g_mutex;
LifeCache g_cache;

QString userName(const QString &root)
{
    return runGit(root, {QStringLiteral("config"), QStringLiteral("user.name")}).out.trimmed();
}

QString userMail(const QString &root)
{
    return runGit(root, {QStringLiteral("config"), QStringLiteral("user.email")}).out.trimmed();
}

bool leftLife(const FileDiff &file, const QSet<QString> &prior)
{
    return file.removed || prior.contains(file.path()) || prior.contains(file.oldPath);
}

QString logPath(const FileDiff &file, bool prior)
{
    if (prior && !file.oldPath.isEmpty() && file.oldPath != QLatin1String("/dev/null"))
        return file.oldPath;
    return file.path();
}

bool liveRev(const QString &rev)
{
    return rev.isEmpty() || rev == QLatin1String(":");
}

bool liveSide(const FileDiff &file, const QString &rightRev, bool prior)
{
    return !file.removed && !prior && liveRev(rightRev);
}

qint64 diskTime(const FileDiff &file, const QString &root)
{
    if (file.modified > 0)
        return file.modified;
    const QFileInfo info(QDir(root).filePath(file.path()));
    return info.exists() ? info.lastModified().toMSecsSinceEpoch() : 0;
}

FileLife diskLife(qint64 when, const QString &who, const QString &mail)
{
    return {who, mail, when, who, mail, when};
}

QHash<QString, QString> histPaths(const QList<FileDiff> &files, const QSet<QString> &prior)
{
    QHash<QString, QString> hist;
    for (const FileDiff &file : files)
        hist.insert(file.path(), logPath(file, leftLife(file, prior)));
    return hist;
}

FileLife lifeOf(const FileDiff &file, const QHash<QString, FileLife> &walked, const QString &root, const QString &who,
                const QString &mail, const QSet<QString> &dirty, const QString &rightRev, bool prior)
{
    FileLife life = walked.value(file.path());
    const qint64 disk = diskTime(file, root);
    if (life.createdAt <= 0)
        return diskLife(disk, who, mail);
    if (liveSide(file, rightRev, prior) && dirty.contains(file.path()) && disk > 0) {
        life.editedBy = who;
        life.editedMail = mail;
        life.editedAt = disk;
    }
    return life;
}

QString walkHead(const QString &rev)
{
    return rev.isEmpty() ? QStringLiteral("HEAD") : rev;
}

QString walkRight(const QString &rightRev)
{
    return liveRev(rightRev) ? QStringLiteral("HEAD") : rightRev;
}

QString walkId(const QString &root, const QString &rev)
{
    const QString id = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--verify"), QStringLiteral("--quiet"), rev})
                           .out.trimmed();
    return id.isEmpty() ? rev : id;
}

QString cacheKey(const QString &root, const QString &leftRev, const QString &rightRev)
{
    return root + QLatin1Char('\n') + walkId(root, walkHead(leftRev)) + QLatin1Char('\n')
        + walkId(root, walkRight(rightRev));
}

bool cacheHas(const LifeCache &cache, const DiffDoc &doc, const QSet<QString> &prior)
{
    for (const FileDiff &file : doc.files) {
        const QHash<QString, FileLife> &walked = leftLife(file, prior) ? cache.left : cache.right;
        if (!walked.contains(file.path()))
            return false;
    }
    return true;
}

LifeCache takeCache()
{
    const QMutexLocker lock(&g_mutex);
    return g_cache;
}

void storeCache(const LifeCache &cache)
{
    const QMutexLocker lock(&g_mutex);
    g_cache = cache;
}

void keepWalked(QHash<QString, FileLife> *life, const QHash<QString, QString> &hist)
{
    for (auto it = hist.cbegin(); it != hist.cend(); ++it) {
        if (!life->contains(it.key()))
            life->insert(it.key(), {});
    }
}

void applyLife(DiffDoc *doc, const QString &root, const QString &rightRev, const QSet<QString> &prior,
               const QHash<QString, FileLife> &right, const QHash<QString, FileLife> &left, const QSet<QString> &dirty,
               const QString &who, const QString &mail)
{
    for (FileDiff &file : doc->files) {
        const bool old = leftLife(file, prior);
        storeLife(&file, lifeOf(file, old ? left : right, root, who, mail, dirty, rightRev, old));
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

QSet<QString> loadDirty(const QString &root, const QString &rightRev)
{
    if (liveRev(rightRev)) {
        const GitCmd status =
            runGit(root, {QStringLiteral("status"), QStringLiteral("--porcelain"), QStringLiteral("-uno")});
        return lifeDirty(status.out, freshPaths(root, rightRev), rightRev == QLatin1String(":"));
    }
    return {};
}

LifeCache fillWalk(const QString &root, const QString &leftRev, const QString &rightRev, const DiffDoc &doc,
                   const QSet<QString> &prior)
{
    const QHash<QString, QString> hist = histPaths(doc.files, prior);
    const QString right = walkRight(rightRev);
    const QString left = walkHead(leftRev);
    QHash<QString, FileLife> rightWalk = walkLife(root, right, hist);
    QHash<QString, FileLife> leftWalk = left == right ? rightWalk : walkLife(root, left, hist);
    keepWalked(&rightWalk, hist);
    keepWalked(&leftWalk, hist);
    return LifeCache{cacheKey(root, leftRev, rightRev), rightWalk, leftWalk};
}

} // namespace

QSet<QString> lifeDirty(const QString &status, const QStringList &fresh, bool staged)
{
    const QStringList dirty = dirtyPaths(status, fresh, staged);
    return QSet<QString>(dirty.begin(), dirty.end());
}

void fillLife(DiffDoc *doc, const QString &root, const QString &leftRev, const QString &rightRev,
              const QSet<QString> &prior)
{
    if (!doc || root.isEmpty())
        return;
    const QString key = cacheKey(root, leftRev, rightRev);
    LifeCache cache = takeCache();
    if (cache.key != key || !cacheHas(cache, *doc, prior)) {
        cache = fillWalk(root, leftRev, rightRev, *doc, prior);
        storeCache(cache);
    }
    applyLife(doc, root, rightRev, prior, cache.right, cache.left, loadDirty(root, rightRev), userName(root),
              userMail(root));
}
