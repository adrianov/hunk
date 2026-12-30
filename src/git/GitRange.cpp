// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

namespace {

QString shortRef(const QString &root, const QString &ref)
{
    return runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--short"), ref}).out.trimmed();
}

bool mergeBase(GitResult &result, const QString &left, const QString &headRef, QString *leftCommit, QString *leftShort,
               const GitFacts *facts)
{
    // `left` equal to the snapshot's merge base is already the answer, for the same head.
    const QString head = headRef.trimmed().isEmpty() ? QStringLiteral("HEAD") : headRef.trimmed();
    if (facts && facts->valid && facts->root == result.root && facts->head == head && left == facts->point) {
        *leftCommit = left;
        *leftShort = shortRef(result.root, *leftCommit);
        return true;
    }
    const GitCmd base = runGit(result.root, {QStringLiteral("merge-base"), left, headRef});
    if (base.code != 0) {
        result.error = base.err.isEmpty() ? QStringLiteral("Cannot find merge base") : base.err;
        return false;
    }
    *leftCommit = base.out.trimmed();
    *leftShort = shortRef(result.root, *leftCommit);
    return true;
}

QString resolveLeft(GitResult &result, const QString &headRef, const GitFacts *facts)
{
    if (!isBranchPoint(result.root, headRef, result.baseRef, facts))
        return result.baseRef;
    const QString point = branchPoint(result.root, headRef, facts);
    if (point.isEmpty())
        result.error = QStringLiteral("Cannot find branching point");
    return point;
}

QStringList conflictNames(const QString &out)
{
    const QStringList lines = out.split(QLatin1Char('\n'));
    QStringList files;
    for (int index = 1; index < lines.size(); ++index) {
        const QString line = lines.at(index).trimmed();
        if (line.isEmpty())
            break;
        files.push_back(line);
    }
    return files;
}

QString conflictLabel(const QString &target, const QStringList &files)
{
    QString text = QStringLiteral("Conflicts with ") + target;
    if (files.isEmpty())
        return text;
    const QStringList shown = files.mid(0, 3);
    text += QStringLiteral(": ") + shown.join(QStringLiteral(", "));
    if (files.size() > shown.size())
        text += QStringLiteral(" +%1").arg(files.size() - shown.size());
    return text;
}

bool isAncestor(const QString &root, const QString &side, const QString &other)
{
    return runGit(root, {QStringLiteral("merge-base"), QStringLiteral("--is-ancestor"), side, other}).code == 0;
}

void noteConflicts(GitResult &result, const QString &headRef, const GitFacts *facts)
{
    const QString target =
        isBranchPoint(result.root, headRef, result.baseRef, facts) ? parentRef(result.root, facts) : result.baseRef;
    if (target.isEmpty() || isAncestor(result.root, target, headRef) || isAncestor(result.root, headRef, target))
        return;
    const GitCmd merged = runGit(result.root, {QStringLiteral("merge-tree"), QStringLiteral("--write-tree"),
                                                QStringLiteral("--name-only"), target, headRef});
    if (merged.code != 1)
        return;
    result.conflict = conflictLabel(target, conflictNames(merged.out));
}

void setMergeLabels(GitResult &result, const QString &headRef, const QString &leftShort)
{
    result.leftLabel = leftShort;
    result.rightLabel = shortRef(result.root, headRef);
    result.title = headRef + QStringLiteral(" vs ") + result.baseRef;
}

// The checked-out branch includes the working tree. Another branch is commits only.
void addRange(QStringList *args, const GitResult &result, const QString &leftCommit, const QString &headRef)
{
    if (headRef == QLatin1String("HEAD") || headRef == result.branch)
        args->append(leftCommit);
    else
        args->append(leftCommit + QStringLiteral("...") + headRef);
}

} // namespace

bool fillMerge(GitResult &result, QStringList *args, const GitFacts *facts)
{
    if (result.baseRef.isEmpty()) {
        result.error = QStringLiteral("No base branch. Set upstream, or type main.");
        return false;
    }
    const QString headRef = result.headRef.isEmpty() ? QStringLiteral("HEAD") : result.headRef;
    const QString left = resolveLeft(result, headRef, facts);
    if (left.isEmpty())
        return false;
    QString leftCommit;
    QString leftShort;
    if (!mergeBase(result, left, headRef, &leftCommit, &leftShort, facts))
        return false;
    setMergeLabels(result, headRef, leftShort);
    noteConflicts(result, headRef, facts);
    result.leftRev = leftCommit;
    result.worktree = headRef == QLatin1String("HEAD") || headRef == result.branch;
    result.rightRev = result.worktree ? QString() : headRef;
    addRange(args, result, leftCommit, headRef);
    return true;
}
