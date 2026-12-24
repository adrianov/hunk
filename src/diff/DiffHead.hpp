// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

// Line shape used to find the block around a change: indent, comment, opener, closer.
QString trimText(const QList<DiffRow> &rows, int at);
bool blankLine(const QList<DiffRow> &rows, int at);
int lineIndent(const QList<DiffRow> &rows, int at);
bool commentLine(const QList<DiffRow> &rows, int at);
bool closerLine(const QList<DiffRow> &rows, int at);
bool opensBlock(const QList<DiffRow> &rows, int at);
bool controlHead(const QList<DiffRow> &rows, int at);
