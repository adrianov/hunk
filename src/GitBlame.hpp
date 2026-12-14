// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>
#include <QVector>

// One line from git blame --porcelain, keyed by the final file line number.
struct BlameLine {
    QString hash;
    QString author;
    qint64 time = 0;
    QString label;
    bool newest = false;
};

struct BlameFile {
    // Index 0 unused; line N is at index N.
    QVector<BlameLine> lines;
    QString newest;
};

// Worktree blame for `path`, including uncommitted lines. Empty on failure.
BlameFile loadBlame(const QString &root, const QString &path);
BlameFile parseBlame(const QString &porcelain);
QString blameLabel(const BlameLine &line, bool newest);
// Fill each line's display label and newest flag from `newest` hash.
void fillBlameLabels(BlameFile *file);
