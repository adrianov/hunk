// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QMetaType>

// One changed row to put back to the left side.
// `entire` replaces that whole line. Otherwise `start` and `end` are character
// offsets in the expanded text on the side `old` names.
struct RevertPick {
    int row = -1;
    bool entire = false;
    bool old = false;
    int start = 0;
    int end = 0;
};

// Empty when `row` is outside a changed block, so the command stays disabled.
// A selection that covers a change is used; otherwise the whole block is.
QList<RevertPick> revertPicks(const QList<DiffRow> &rows, int row, bool selected, int fromRow, int fromPos, int toRow,
                              int toPos, bool old);

// Right-side lines after `picks`. `left` and `right` are the original file lines.
// `leftEnds` and `rightEnds` use the same codes as `SideText::ends`. When `ends` is set,
// it receives one code per output line: a right line keeps its ending, and a restored
// left-only line uses the left ending.
QStringList revertLines(const QStringList &left, const QStringList &right, const QList<DiffRow> &rows,
                        const QList<RevertPick> &picks, const QList<int> &leftEnds = {},
                        const QList<int> &rightEnds = {}, QList<int> *ends = nullptr);

Q_DECLARE_METATYPE(RevertPick)
