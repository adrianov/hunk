// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QSet>

// Keep the function or block around each change, and a comment above that block.
void pinBlocks(QSet<int> *shown, const QList<DiffRow> &rows);
