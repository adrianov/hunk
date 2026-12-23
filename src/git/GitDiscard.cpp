// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include <QDir>
#include <QFile>

namespace {

QByteArray batchSpecs(const QString &source, const QStringList &paths)
{
    QByteArray input;
    for (const QString &path : paths)
        input += (source + QLatin1Char(':') + path + QLatin1Char('\n')).toUtf8();
    return input;
}

void sortBatch(const QStringList &paths, const QString &out, QStringList *restore, QStringList *drop)
{
    const QStringList lines = out.split(QLatin1Char('\n'));
    for (int index = 0; index < paths.size(); ++index) {
        const QString line = index < lines.size() ? lines.at(index) : QString();
        if (line.endsWith(QLatin1String(" missing")))
            drop->append(paths.at(index));
        else
            restore->append(paths.at(index));
    }
}

bool partitionPaths(const QString &root, const QString &source, const QStringList &paths, QStringList *restore,
                    QStringList *drop, QString *error)
{
    const GitCmd checked = runGit(root, {QStringLiteral("cat-file"), QStringLiteral("--batch-check")},
                                  batchSpecs(source, paths));
    if (checked.code != 0) {
        *error = checked.err.isEmpty() ? QStringLiteral("git cat-file failed") : checked.err;
        return false;
    }
    sortBatch(paths, checked.out, restore, drop);
    return true;
}

bool restorePaths(const QString &root, const QString &source, const QStringList &paths, QString *error)
{
    QStringList args{QStringLiteral("restore"), QStringLiteral("--source=") + source, QStringLiteral("--staged"),
                     QStringLiteral("--worktree"), QStringLiteral("--")};
    args += paths;
    const GitCmd cmd = runGit(root, args);
    if (cmd.code == 0)
        return true;
    *error = cmd.err.isEmpty() ? QStringLiteral("git restore failed") : cmd.err;
    return false;
}

bool dropPaths(const QString &root, const QStringList &paths, QString *error)
{
    QStringList args{QStringLiteral("rm"), QStringLiteral("-f"), QStringLiteral("--ignore-unmatch"),
                     QStringLiteral("--")};
    args += paths;
    const GitCmd rm = runGit(root, args);
    if (rm.code != 0) {
        *error = rm.err.isEmpty() ? QStringLiteral("git rm failed") : rm.err;
        return false;
    }
    for (const QString &path : paths) {
        const QString disk = QDir(root).filePath(path);
        if (QFile::exists(disk) && !QFile::remove(disk)) {
            *error = QStringLiteral("Cannot delete ") + path;
            return false;
        }
    }
    return true;
}

} // namespace

bool discardPaths(const QString &root, const QString &source, const QStringList &paths, QString *error)
{
    if (root.isEmpty() || source.isEmpty() || paths.isEmpty())
        return true;
    QStringList restore;
    QStringList drop;
    if (!partitionPaths(root, source, paths, &restore, &drop, error))
        return false;
    if (!restore.isEmpty() && !restorePaths(root, source, restore, error))
        return false;
    return drop.isEmpty() || dropPaths(root, drop, error);
}

QString discardSource(DiffMode mode, bool worktree, const QString &leftRev)
{
    if (mode == DiffMode::LastCommit || ((mode == DiffMode::Today || mode == DiffMode::MergeRequest) && !worktree))
        return {};
    return leftRev;
}
