// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QFont>
#include <QRect>
#include <QString>

class QPainter;

// Width of a size note on a file header, and the elided paint.
int noteWidth(const QFont &font, const QString &when);
QString fitNote(const QFont &font, const QRect &rect, const QString &when, int statsW, int titleX);
void drawNote(QPainter &painter, const QRect &rect, int baseline, const QFont &font, const QString &when, int statsW);
// Two-line created/modified block: names on the left, dates and clocks on the right, kept left of the add/remove counts.
int drawLife(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file, int statsW);
