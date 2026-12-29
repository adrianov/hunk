// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

class QColor;
class QFont;
class QPainter;

QList<WordSpan> shownWords(const QList<WordSpan> &words, int size);
QList<SynSpan> shownSyn(const QList<SynSpan> &syn, int size);
QList<Piece> sidePieces(const QString &text, const QList<WordSpan> &words, const QList<SynSpan> &syn, const QFont &font,
                        int width);
void paintCode(QPainter &painter, int x, int top, int lineH, const QString &text, const QList<Piece> &pieces,
               const QColor &plain, const QColor &wordBg);
