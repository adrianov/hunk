// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QSet>

// One visible step on a single side: a file line, or a fold of unchanged rows.
struct SideStep {
    bool fold = false;
    int row = 0;
    int last = 0;
};

// Lines and folds on one side, in file order. Empty alignment rows are left out.
QList<SideStep> sideSteps(const QList<DiffRow> &rows, const QSet<int> &open, bool old, bool markdown = false);
QList<SideStep> sideSteps(const FileDiff &file, const QSet<int> &open, bool old);
