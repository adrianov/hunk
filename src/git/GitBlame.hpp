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
// Give each commit a color different from every commit beside it.
void fillBlameTones(BlameFile *file);
// Fill each line's display label, newest flag, and that color.
void fillBlameLabels(BlameFile *file);
