// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHash>
#include <QSet>

namespace {

QStringList nullPaths(const QString &out)
{
    QStringList paths = out.split(QChar(u'\0'), Qt::SkipEmptyParts);
    paths.removeIf([](const QString &path) { return path.endsWith(QLatin1Char('/')); });
    return paths;
}

bool listedFile(const QString &root, const QString &path)
{
    return QFileInfo(QDir(root).filePath(path)).isFile();
}

bool sameStamp(const QString &root, const FileDiff &prior)
{
    if (prior.modified <= 0)
        return false;
    const QFileInfo info(QDir(root).filePath(prior.path()));
    return info.exists() && info.lastModified().toMSecsSinceEpoch() == prior.modified;
}

QHash<QString, FileDiff> plainPrior(const QList<FileDiff> &prior)
{
    QHash<QString, FileDiff> files;
    for (const FileDiff &file : prior) {
        if (file.plain && !file.opened)
            files.insert(file.path(), file);
    }
    return files;
}

FileDiff stubPlain(const QString &root, const QString &path)
{
    FileDiff file;
    file.oldPath = path;
    file.newPath = path;
    file.plain = true;
    file.pending = true;
    const QFileInfo info(QDir(root).filePath(path));
    file.modified = info.lastModified().toMSecsSinceEpoch();
    file.guessRows = qBound(1, int(info.size() / 48), 2000);
    return file;
}

FileDiff takePlain(const QHash<QString, FileDiff> &priors, const QString &root, const QString &path)
{
    const auto found = priors.constFind(path);
    if (found != priors.cend() && sameStamp(root, *found))
        return *found;
    return stubPlain(root, path);
}

} // namespace

// Same comparison as Uncommitted: HEAD on the left, the worktree on the right.
void fillProject(GitResult &result, const QString &headShort, QStringList *args)
{
    result.leftLabel = headShort;
    result.leftRev = QStringLiteral("HEAD");
    result.worktree = true;
    result.rightRev.clear();
    result.rightLabel = QStringLiteral("Worktree");
    result.title = result.branch + QStringLiteral(" project");
    *args << QStringLiteral("HEAD");
}

QStringList projectFiles(const QString &root)
{
    if (root.isEmpty())
        return {};
    const GitCmd listed = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-z"), QStringLiteral("--cached"),
                                        QStringLiteral("--others"), QStringLiteral("--exclude-standard")});
    if (listed.code != 0)
        return {};
    QStringList paths;
    for (const QString &path : nullPaths(listed.out)) {
        if (listedFile(root, path))
            paths.append(path);
    }
    return paths;
}

void addProjectFiles(GitResult *result, const QList<FileDiff> &prior, const GitProgress &report)
{
    if (!result || result->root.isEmpty())
        return;
    const QHash<QString, FileDiff> priors = plainPrior(prior);
    QSet<QString> have;
    for (const FileDiff &file : result->doc.files)
        have.insert(file.path());
    const QStringList candidates = projectFiles(result->root);
    if (report)
        report(QStringLiteral("Listing project files…"));
    for (const QString &path : candidates) {
        if (have.contains(path))
            continue;
        have.insert(path);
        const FileDiff file = takePlain(priors, result->root, path);
        if (!file.path().isEmpty())
            result->doc.files.append(file);
    }
}

// Every readable regular file under a directory that has no git: hidden
// entries stay hidden, symlinked folders are not followed, huge files wait.
QStringList dirWalk(const QString &root)
{
    constexpr qint64 hugeFile = 32 * 1024 * 1024;
    QDirIterator walk(root, QDir::Files | QDir::Readable | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    QStringList paths;
    while (walk.hasNext()) {
        const QString path = walk.next();
        if (path.contains(QLatin1String("/.")))
            continue;
        if (QFileInfo(path).size() > hugeFile)
            continue;
        paths.append(QDir(root).relativeFilePath(path));
    }
    paths.sort();
    return paths;
}

void addDirFiles(GitResult *result, const QList<FileDiff> &prior, const GitProgress &report)
{
    if (!result || result->root.isEmpty())
        return;
    const QHash<QString, FileDiff> priors = plainPrior(prior);
    const QStringList paths = dirWalk(result->root);
    if (report)
        report(QStringLiteral("Reading files… %1").arg(paths.size()));
    for (const QString &path : paths) {
        const FileDiff file = takePlain(priors, result->root, path);
        if (!file.path().isEmpty())
            result->doc.files.append(file);
    }
}

// A directory without git: browse its files straight from disk, like Project
// mode without the diff.
void fillDir(GitResult *result, const QString &startPath, const QList<FileDiff> &prior, const GitProgress &report)
{
    result->mode = DiffMode::Project;
    result->error.clear();
    result->root = QDir::cleanPath(startPath);
    result->rightLabel = QStringLiteral("Files");
    result->title = QFileInfo(result->root).fileName();
    addDirFiles(result, prior, report);
}
