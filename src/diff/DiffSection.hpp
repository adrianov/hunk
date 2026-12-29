// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QSet>

// Keep a Markdown heading section open when a line in that section changed.
void pinMarkdown(QSet<int> *shown, const QList<DiffRow> &rows);
