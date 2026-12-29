// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QSet>

// One hidden stretch of unchanged rows, inclusive.
struct FoldSpan {
    int first = 0;
    int last = 0;
};

constexpr int kFoldStep = 20;
constexpr int kFoldEdge = 64;
constexpr int kFoldWide = 200;

// Hidden stretches of unchanged lines. Rows in `open` stay visible.
// The function or block around each change stays open, and so does a comment above it.
// When lines outside a git hunk were loaded, a hunk of at most kFoldWide unchanged lines stays open.
// Longer stretches, lines outside that hunk, and a file whose outside lines were not loaded collapse.
QList<FoldSpan> foldSpans(const QList<DiffRow> &rows, const QSet<int> &open, bool markdown = false);
QList<FoldSpan> foldSpans(const FileDiff &file, const QSet<int> &open);

// `open`, plus every folded stretch that contains a hit, so those lines stay visible.
QSet<int> unfoldHits(const QList<DiffRow> &rows, const QSet<int> &open, const QSet<int> &hits, bool markdown = false);
QSet<int> unfoldHits(const FileDiff &file, const QSet<int> &open, const QSet<int> &hits);
// Markdown files keep a changed heading section open, like a function.
bool foldMarkdown(const FileDiff &file);
