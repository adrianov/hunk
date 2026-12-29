// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>
#include <QVector>

// The last base color is reserved for uncommitted lines.
constexpr int kBlameTones = 10;

// One line from git blame --porcelain, keyed by the final file line number.
struct BlameLine {
    QString hash;
    QString author;
    QString mail;
    QString summary;
    qint64 time = 0;
    QString date;
    bool newest = false;
    int tone = 0;
};

struct BlameFile {
    // Index 0 unused; line N is at index N.
    QVector<BlameLine> lines;
    QString newest;
};

// Old and new sides of one file. Either side is empty when that revision has no blame.
struct BlameSides {
    BlameFile left;
    BlameFile right;
};

// Blame for `path` at `rev`. Empty `rev` is the worktree; ":" is the index. Empty on failure.
// Whitespace-only edits and moved lines stay with the previous commit.
BlameFile loadBlame(const QString &root, const QString &rev, const QString &path);
// Last commit that changed a binary or picture. Empty when that revision has no such file.
BlameFile loadFileBlame(const QString &root, const QString &rev, const QString &path);
// Left blame of `oldPath` at `leftRev`, and right blame of `newPath` at `rightRev`.
// A binary file uses the last commit on each side, not line blame.
BlameSides loadBlameSides(const QString &root, const QString &leftRev, const QString &rightRev, const QString &oldPath,
                          const QString &newPath, bool binary = false);
BlameFile parseBlame(const QString &porcelain);
// Git uses an all-zero object ID for uncommitted lines, regardless of ID length.
bool isWorkHash(QStringView hash);
// Both panes share commit colors, but each marks its own newest commit.
void fillBlameLabels(BlameSides &sides);
