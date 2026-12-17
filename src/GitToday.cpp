// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

namespace {

bool homeBranch(const QString &branch)
{
    return branch == QLatin1String("main") || branch == QLatin1String("master");
}

bool dirtyWork(const QString &root)
{
    const GitCmd status = runGit(root, {QStringLiteral("status"), QStringLiteral("--porcelain")});
    return status.code == 0 && !status.out.trimmed().isEmpty();
}

bool committedToday(const QString &root)
{
    const GitCmd today = runGit(root, {QStringLiteral("rev-list"), QStringLiteral("-1"), QStringLiteral("--first-parent"),
                                        QStringLiteral("--since=midnight"), QStringLiteral("HEAD")});
    return today.code == 0 && !today.out.trimmed().isEmpty();
}

QString beforeToday(const QString &root)
{
    const GitCmd prior = runGit(root, {QStringLiteral("log"), QStringLiteral("-1"), QStringLiteral("--first-parent"),
                                        QStringLiteral("--format=%h"), QStringLiteral("--before=midnight"),
                                        QStringLiteral("HEAD")});
    return prior.code == 0 ? prior.out.trimmed() : QString();
}

void useEmpty(GitResult &result)
{
    result.leftRev = runGit(result.root, {QStringLiteral("hash-object"), QStringLiteral("-t"), QStringLiteral("tree"),
                                           QStringLiteral("/dev/null")}).out.trimmed();
    result.leftLabel = QStringLiteral("Empty");
}

} // namespace

// main and master have no merge request. Prefer a dirty worktree, then commits since local midnight.
DiffMode settleMode(const QString &branch, DiffMode mode, bool pick, const QString &root)
{
    if (!pick || !homeBranch(branch))
        return mode;
    if (dirtyWork(root))
        return DiffMode::Uncommitted;
    if (committedToday(root))
        return DiffMode::Today;
    return DiffMode::LastCommit;
}

// Commits since local midnight, against the last first-parent commit from before then.
void fillToday(GitResult &result, const QString &headShort, QStringList *args)
{
    const QString left = beforeToday(result.root);
    if (left.isEmpty())
        useEmpty(result);
    else {
        result.leftRev = left;
        result.leftLabel = left;
    }
    result.rightRev = headShort;
    result.rightLabel = headShort;
    result.title = result.branch + QStringLiteral(" today ") + headShort;
    *args << result.leftRev << headShort;
}
