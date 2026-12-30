// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitRepo.hpp"

#include "DiffParse.hpp"
#include "GitDetail.hpp"

#include <QDir>
#include <QFileInfo>

void joinIndexRenames(GitResult *result);

namespace {

QStringList diffFlags()
{
    return {QStringLiteral("diff"), QStringLiteral("-w"), QStringLiteral("-W"),
            QStringLiteral("--no-prefix"), QStringLiteral("--find-renames"),
            QStringLiteral("--diff-algorithm=histogram")};
}

void fillWorktree(GitResult &result, const QString &headShort, bool staged, QStringList *args)
{
    result.leftLabel = headShort;
    result.leftRev = QStringLiteral("HEAD");
    result.worktree = !staged;
    result.rightRev = staged ? QStringLiteral(":") : QString();
    if (staged) {
        result.rightLabel = QStringLiteral("Index");
        result.title = result.branch + QStringLiteral(" staged");
        *args << QStringLiteral("--cached");
        return;
    }
    result.rightLabel = QStringLiteral("Worktree");
    result.title = result.branch + QStringLiteral(" uncommitted");
    *args << QStringLiteral("HEAD");
}

bool applyMode(GitResult &result, DiffMode mode, const QString &headShort, QStringList *args, const GitFacts *facts)
{
    if (mode == DiffMode::MergeRequest)
        return fillMerge(result, args, facts);
    if (mode == DiffMode::LastCommit)
        fillLast(result, headShort, args);
    else if (mode == DiffMode::Today)
        fillToday(result, headShort, args, facts);
    else if (mode == DiffMode::Project)
        fillProject(result, headShort, args);
    else
        fillWorktree(result, headShort, mode == DiffMode::Staged, args);
    return true;
}

// Runs the diff command and parses its files into the document.
bool readDiffText(GitResult &result, const QStringList &args, const GitProgress &report)
{
    const GitCmd diff = runGit(result.root, args);
    if (diff.code != 0) {
        result.error = diff.err.isEmpty() ? QStringLiteral("git diff failed") : diff.err;
        return false;
    }
    result.diffText = diff.out;
    addUntracked(&result);
    result.doc = parseDiff(result.diffText);
    joinIndexRenames(&result);
    report(QStringLiteral("Reading changes… %1 files").arg(result.doc.files.size()));
    return true;
}

bool runDiff(GitResult &result, const QStringList &args, const QList<FileDiff> &prior, const GitProgress &report)
{
    if (!readDiffText(result, args, report))
        return false;
    fillDocGaps(&result.doc, result);
    seedModified(&result.doc, result.root);
    if (result.mode == DiffMode::Project) {
        addProjectFiles(&result, prior, report);
        report(QStringLiteral("Reading changes… %1 files").arg(result.doc.files.size()));
    }
    return true;
}

void pickRefs(GitResult &result, const QString &baseRef, const QString &headRef, const GitFacts *facts)
{
    result.drift = branchDrift(result.root);
    result.headRef = headRef.trimmed().isEmpty() ? result.branch : headRef.trimmed();
    result.bases = baseChoices(result.root, result.headRef, facts);
    result.branches = branchRefs(result.root, result.branch);
    const QString base = baseRef.trimmed();
    result.baseRef =
        base.isEmpty() || isBranchPoint(result.root, result.headRef, base, facts) ? result.bases.value(0) : base;
}

bool reuseOrPick(GitResult &result, DiffMode mode, const QString &baseRef, const QString &followed,
                 const QString &previous, bool quiet, bool follow, const GitFacts *facts, const GitProgress &report)
{
    report(QStringLiteral("Reading refs…"));
    if (reuseDiff(result, mode, baseRef, followed, previous, quiet, follow, facts)) {
        result.unchanged = true;
        return true;
    }
    pickRefs(result, baseRef, result.headRef, facts);
    return false;
}

} // namespace

GitResult loadGit(const QString &startPath, DiffMode mode, const QString &baseRef, const QString &headRef,
                  const QString &previous, bool quiet, bool listIgnored, bool follow, bool pick,
                  const QList<FileDiff> &prior, const GitProgress &report)
{
    GitResult result;
    result.mode = mode;
    report(QStringLiteral("Reading repository…"));
    QString headShort;
    if (!openRepo(result, startPath, listIgnored, &headShort, report))
        return result;
    mode = settleMode(result.branch, mode, pick, result.root);
    result.mode = mode;
    // One snapshot of parent, bases, and branching point feeds the whole load.
    const QString followed = followedHead(result, headRef, follow);
    const GitFacts facts = gitFacts(result.root, followed, result.branch);
    if (reuseOrPick(result, mode, baseRef, followed, previous, quiet, follow, &facts, report))
        return result;
    result.stamp = stampKey(mode, result.baseRef, result.headRef, result.diskStamp);
    report(QStringLiteral("Reading changes…"));
    QStringList args = diffFlags();
    if (!applyMode(result, mode, headShort, &args, &facts))
        return result;
    runDiff(result, args, prior, report);
    return result;
}
