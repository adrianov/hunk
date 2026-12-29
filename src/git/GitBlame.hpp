// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>
#include <QVector>

// How many distinct blame colors. Neighboring commits pick tones far apart on this wheel.
constexpr int kBlameTones = 10;

// One line from git blame --porcelain, keyed by the final file line number.
struct BlameLine {
    QString hash;
    QString author;
    QString mail;
    QString summary;
    qint64 time = 0;
    QString label;
    bool newest = false;
    int tone = 0;
    QString head;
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
// Left blame of `oldPath` at `leftRev`, and right blame of `newPath` at `rightRev`.
BlameSides loadBlameSides(const QString &root, const QString &leftRev, const QString &rightRev, const QString &oldPath,
                          const QString &newPath);
BlameFile parseBlame(const QString &porcelain);
QString blameLabel(const BlameLine &line, bool newest);
QString blameHead(const BlameLine &line);
// Give each commit a color different from every commit beside it.
void fillBlameTones(BlameFile *file);
// Fill each line's display label, newest flag, and that color.
void fillBlameLabels(BlameFile *file);
