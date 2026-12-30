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

GitCmd runGit(const QString &cwd, const QStringList &args, const QByteArray &input = {});
QString branchPointName();
QString parentRef(const QString &root);
QString branchPointLabel(const QString &root, const QString &headRef);
QString forkLabel(const QString &root, const QString &headRef);
bool isBranchPoint(const QString &root, const QString &headRef, const QString &ref);
QStringList baseRefs(const QString &root);
QStringList baseChoices(const QString &root, const QString &headRef);
QStringList branchRefs(const QString &root, const QString &current);
QString branchPoint(const QString &root, const QString &headRef);
QString refState(const QString &root);
QString mainStamp(const QString &root);
QString branchDrift(const QString &root);
QStringList ignoredDirs(const QString &root);
QString stampKey(DiffMode mode, const QString &baseRef, const QString &headRef, const QString &disk);
// Paths changed in `status`, plus untracked `fresh` unless `staged` is the index side.
QStringList dirtyPaths(const QString &status, const QStringList &fresh, bool staged);
bool reuseDiff(GitResult &result, DiffMode mode, const QString &baseRef, const QString &headRef, const QString &previous,
               bool quiet, bool follow);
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
bool fillMerge(GitResult &result, QStringList *args);
void fillLast(GitResult &result, const QString &headShort, QStringList *args);
void fillToday(GitResult &result, const QString &headShort, QStringList *args);
void fillProject(GitResult &result, const QString &headShort, QStringList *args);
// Tracked and untracked worktree files, including pictures and binaries.
QStringList projectFiles(const QString &root);
// Append worktree files that the uncommitted diff does not already list.
// Reuses `prior` plain entries whose worktree mtime is unchanged.
void addProjectFiles(GitResult *result, const QList<FileDiff> &prior = {});
// Fill the document with the files of a directory that has no git.
void addDirFiles(GitResult *result, const QList<FileDiff> &prior = {});
// A directory without git: browse its files straight from disk, like Project
// mode without the diff.
void fillDir(GitResult *result, const QString &startPath, const QList<FileDiff> &prior = {});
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
