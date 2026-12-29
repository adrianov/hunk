// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QFont>
#include <QRect>
#include <QString>

class QPainter;

// Width of the created/modified note on a file header, and the elided paint.
int noteWidth(const QFont &font, const QString &when);
QString fitNote(const QFont &font, const QRect &rect, const QString &when, int statsW, int titleX);
void drawNote(QPainter &painter, const QRect &rect, int baseline, const QFont &font, const QString &when, int statsW);
