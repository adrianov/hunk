// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include <QDir>
#include <QFileInfo>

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

} // namespace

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

void addProjectFiles(GitResult *result)
{
    if (!result || result->root.isEmpty())
        return;
    for (const QString &path : projectFiles(result->root)) {
        if (fileNamed(result->doc, path) >= 0)
            continue;
        FileDiff file;
        if (loadWorkFile(result->root, path, &file))
            result->doc.files.append(file);
    }
}
