// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitRepo.hpp"

#include "GitDetail.hpp"

#include <QDir>
#include <QFileInfo>

namespace {

bool readCwd(GitResult &result, const QString &startPath, QString *cwd)
{
    const QFileInfo info(QDir::cleanPath(startPath));
    if (!info.exists()) {
        result.error = QStringLiteral("Path does not exist");
        return false;
    }
    *cwd = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    return true;
}

bool readRoot(GitResult &result, const QString &cwd)
{
    const GitCmd top = runGit(cwd, {QStringLiteral("rev-parse"), QStringLiteral("--show-toplevel")});
    if (top.code != 0) {
        result.error = top.err.isEmpty() ? QStringLiteral("Not a git repository") : top.err;
        return false;
    }
    result.root = QDir::cleanPath(top.out.trimmed());
    return true;
}

void readBranch(GitResult &result)
{
    const GitCmd branch = runGit(result.root, {QStringLiteral("rev-parse"), QStringLiteral("--abbrev-ref"), QStringLiteral("HEAD")});
    result.branch = branch.code == 0 ? branch.out.trimmed() : QStringLiteral("HEAD");
    if (result.branch.isEmpty())
        result.branch = QStringLiteral("HEAD");
}

bool readHead(GitResult &result, QString *headShort)
{
    const GitCmd head = runGit(result.root, {QStringLiteral("rev-parse"), QStringLiteral("--short"), QStringLiteral("HEAD")});
    if (head.code != 0) {
        result.error = head.err.isEmpty() ? QStringLiteral("No commits yet") : head.err;
        result.bases = baseChoices(result.root, result.branch);
        result.branches = branchRefs(result.root, result.branch);
        return false;
    }
    *headShort = head.out.trimmed();
    return true;
}

void fillIgnored(GitResult &result)
{
    result.ignored = ignoredDirs(result.root);
    result.ignoredReady = true;
}

} // namespace

// Resolves the start path to a git worktree, or to a plain directory when
// there is no git, and fills the branch facts it can read right away.
bool openRepo(GitResult &result, const QString &startPath, bool listIgnored, QString *headShort,
              const GitProgress &report)
{
    QString cwd;
    if (!readCwd(result, startPath, &cwd))
        return false;
    if (!readRoot(result, cwd)) {
        if (QFileInfo(cwd).isDir())
            fillDir(&result, cwd, {}, report);
        return false;
    }
    result.repo = true;
    if (listIgnored)
        fillIgnored(result);
    readBranch(result);
    return readHead(result, headShort);
}
