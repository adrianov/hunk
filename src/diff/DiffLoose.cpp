// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffLoose.hpp"

#include "DiffFold.hpp"

namespace {

bool onSide(const DiffRow &row, bool old)
{
    return (old ? row.leftNum : row.rightNum) > 0;
}

} // namespace

QList<SideStep> sideSteps(const FileDiff &file, const QSet<int> &open, bool old)
{
    return sideSteps(file.rows, open, old, foldMarkdown(file));
}

QList<SideStep> sideSteps(const QList<DiffRow> &rows, const QSet<int> &open, bool old, bool markdown)
{
    const QList<FoldSpan> folds = foldSpans(rows, open, markdown);
    QList<SideStep> steps;
    int foldAt = 0;
    for (int row = 0; row < rows.size();) {
        if (foldAt < folds.size() && folds.at(foldAt).first == row) {
            steps.push_back(SideStep{true, folds.at(foldAt).first, folds.at(foldAt).last});
            row = folds.at(foldAt).last + 1;
            ++foldAt;
            continue;
        }
        if (onSide(rows.at(row), old))
            steps.push_back(SideStep{false, row, row});
        ++row;
    }
    return steps;
}
