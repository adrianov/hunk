// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"
#include "DiffRevert.hpp"
#include "GitRepo.hpp"

#include <QList>
#include <QString>
#include <QStringList>

struct GitCmd {
    int code = -1;
    QString out;
    QString err;
};

// Parent and branching facts about one head, so a load resolves them once.
// `point` is the merge base of `parent` and `head`; empty when unresolvable.
struct GitFacts {
    QString root;
    QString head;   // normalized headRef the facts were computed for
    QString branch; // checkout branch name, for branchOf(HEAD)
    QString origin; // origin/HEAD short name
    QString upstream;
    QStringList bases;
    QString parent;
    QString parentCommit;
    QString point;
    bool valid = false;
};

GitFacts gitFacts(const QString &root, const QString &headRef, const QString &branch);
GitCmd runGit(const QString &cwd, const QStringList &args, const QByteArray &input = {});
QString branchPointName();
QString parentRef(const QString &root, const GitFacts *facts = nullptr);
QString branchPointLabel(const QString &root, const QString &headRef, const GitFacts *facts = nullptr);
QString forkLabel(const QString &root, const QString &headRef, const GitFacts *facts = nullptr);
bool isBranchPoint(const QString &root, const QString &headRef, const QString &ref, const GitFacts *facts = nullptr);
QStringList baseRefs(const QString &root, const GitFacts *facts = nullptr);
QStringList baseChoices(const QString &root, const QString &headRef, const GitFacts *facts = nullptr);
QStringList branchRefs(const QString &root, const QString &current);
QString branchPoint(const QString &root, const QString &headRef, const GitFacts *facts = nullptr);
QString refState(const QString &root);
QString mainStamp(const QString &root);
QString branchDrift(const QString &root);
QStringList ignoredDirs(const QString &root);
QString stampKey(DiffMode mode, const QString &baseRef, const QString &headRef, const QString &disk);
// Paths changed in `status`, plus untracked `fresh` unless `staged` is the index side.
QStringList dirtyPaths(const QString &status, const QStringList &fresh, bool staged);
QString followedHead(const GitResult &result, const QString &headRef, bool follow);
// The whole load pipeline: repository, refs, then the diff for one mode, with
// stage texts reported through `report` while it runs.
GitResult loadGit(const QString &startPath, DiffMode mode, const QString &baseRef, const QString &headRef,
                  const QString &previous, bool quiet, bool listIgnored, bool follow, bool pick,
                  const QList<FileDiff> &prior, const GitProgress &report);
// Resolves the start path to a git worktree, or to a plain directory when there is no git.
bool openRepo(GitResult &result, const QString &startPath, bool listIgnored, QString *headShort,
              const GitProgress &report);
bool reuseDiff(GitResult &result, DiffMode mode, const QString &baseRef, const QString &headRef, const QString &previous,
               bool quiet, bool follow, const GitFacts *facts = nullptr);
void addUntracked(GitResult *result);
// Put worktree and index paths back to `source`, or delete a path that is not in that revision.
bool discardPaths(const QString &root, const QString &source, const QStringList &paths, QString *error);
// Put `picks` on the right side back to the left. `rightRev` empty is the worktree; ":" is the index.
bool revertFile(const QString &root, const QString &leftRev, const QString &rightRev, const FileDiff &file,
                const QList<RevertPick> &picks, QString *error);
// Rebuild one file after a revert. Empty rows means that file now matches the left side.
bool loadReverted(const QString &root, const QString &leftRev, const QString &rightRev, const FileDiff &prior,
                  FileDiff *out, QString *error);
// Revision for Discard Changes, or empty when that action does not apply.
QString discardSource(DiffMode mode, bool worktree, const QString &leftRev);
bool fillMerge(GitResult &result, QStringList *args, const GitFacts *facts = nullptr);
void fillLast(GitResult &result, const QString &headShort, QStringList *args);
void fillToday(GitResult &result, const QString &headShort, QStringList *args, const GitFacts *facts = nullptr);
void fillProject(GitResult &result, const QString &headShort, QStringList *args);
// Tracked and untracked worktree files, including pictures and binaries.
QStringList projectFiles(const QString &root);
// Append worktree files that the uncommitted diff does not already list.
// Reuses `prior` plain entries whose worktree mtime is unchanged.
void addProjectFiles(GitResult *result, const QList<FileDiff> &prior = {}, const GitProgress &report = {});
// Fill the document with the files of a directory that has no git.
void addDirFiles(GitResult *result, const QList<FileDiff> &prior = {}, const GitProgress &report = {});
// A directory without git: browse its files straight from disk, like Project
// mode without the diff.
void fillDir(GitResult *result, const QString &startPath, const QList<FileDiff> &prior = {},
             const GitProgress &report = {});
// On main or master, when opening: a dirty worktree, then commits since local midnight, then the last commit.
DiffMode settleMode(const QString &branch, DiffMode mode, bool pick, const QString &root);
void fillDocGaps(DiffDoc *doc, const GitResult &result);
// Tracked and untracked worktree files whose text contains `query`. Binary files are skipped.
QStringList grepFiles(const QString &root, const QString &query);
// Tracked and untracked worktree paths whose path contains `query` (case-insensitive).
QStringList nameFiles(const QString &root, const QString &query);
// Tracked and untracked files directly under `folder` (empty for the repository root).
QStringList dirFiles(const QString &root, const QString &folder);
// Those paths as opened unchanged FileDiffs. Reuses `prior` entries whose worktree mtime is unchanged.
QList<FileDiff> dirPlain(const QString &root, const QString &folder, const QList<FileDiff> &prior = {});
