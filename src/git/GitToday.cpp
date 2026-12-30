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

QString upstreamName(const QString &root)
{
    const GitCmd upstream = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--abbrev-ref"),
                                          QStringLiteral("HEAD@{upstream}")});
    if (upstream.code != 0)
        return {};
    const QString name = upstream.out.trimmed();
    if (name.isEmpty() || name.contains(QLatin1String("@{")))
        return {};
    return name;
}

QString fullRev(const QString &root, const QString &rev)
{
    return runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--verify"), QStringLiteral("--quiet"), rev})
        .out.trimmed();
}

bool sameRev(const QString &root, const QString &left, const QString &right)
{
    const QString got = fullRev(root, left);
    return !got.isEmpty() && got == fullRev(root, right);
}

bool namesHead(const QString &root, const QString &name)
{
    if (name.isEmpty() || name == QLatin1String("HEAD"))
        return false;
    return sameRev(root, name, QStringLiteral("HEAD"));
}

QString tipName(const QString &root, const QString &branch)
{
    const QString upstream = upstreamName(root);
    if (namesHead(root, upstream))
        return upstream;
    if (namesHead(root, branch))
        return branch;
    return QStringLiteral("HEAD");
}

int todayCount(const QString &root)
{
    const GitCmd count = runGit(root, {QStringLiteral("rev-list"), QStringLiteral("--count"), QStringLiteral("--first-parent"),
                                        QStringLiteral("--since=midnight"), QStringLiteral("HEAD")});
    return count.code == 0 ? count.out.trimmed().toInt() : 0;
}

// The branch this work sits on, when that branch still names the commit from before today.
QString stackedBase(const QString &root, const QString &branch, const QString &left, const GitFacts *facts)
{
    const QString cut = forkLabel(root, branch, facts);
    return !cut.isEmpty() && sameRev(root, cut, left) ? cut : QString();
}

// `origin/main~4` when four first-parent commits landed on that tip today, or the tip itself.
QString todayBase(const QString &root, const QString &branch, const QString &left, int count, QString *tip)
{
    *tip = tipName(root, branch);
    const QString label = count < 1 ? *tip : *tip + QLatin1Char('~') + QString::number(count);
    return sameRev(root, label, left) ? label : QString();
}

void setTodaySide(GitResult &result, const QString &left, const GitFacts *facts)
{
    result.leftRev = left;
    QString tip;
    const int count = todayCount(result.root);
    QString base = todayBase(result.root, result.branch, left, count, &tip);
    if (count < 1) {
        const QString cut = stackedBase(result.root, result.branch, left, facts);
        if (!cut.isEmpty())
            base = cut;
    }
    result.leftLabel = base.isEmpty() ? left : base;
    result.rightLabel = tip;
}

void useEmpty(GitResult &result)
{
    result.leftRev = runGit(result.root, {QStringLiteral("hash-object"), QStringLiteral("-t"), QStringLiteral("tree"),
                                           QStringLiteral("/dev/null")}).out.trimmed();
    result.leftLabel = QStringLiteral("Empty");
    result.rightLabel = tipName(result.root, result.branch);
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

// Commits since local midnight, plus the worktree, against the last first-parent commit from before then.
void fillToday(GitResult &result, const QString &headShort, QStringList *args, const GitFacts *facts)
{
    const QString left = beforeToday(result.root);
    if (left.isEmpty())
        useEmpty(result);
    else
        setTodaySide(result, left, facts);
    result.worktree = true;
    result.rightRev.clear();
    result.title = result.branch + QStringLiteral(" today ") + headShort;
    *args << result.leftRev;
}
