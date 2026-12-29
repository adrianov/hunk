// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffSyntax.hpp"

#include "DiffColors.hpp"

#include <QFont>
#include <QFontMetrics>
#include <QPainter>

namespace {

void paintPiece(QPainter &painter, int *x, int baseline, int top, int height, const QString &fragment,
                const QColor &color, bool changed, const QColor &wordBg)
{
    const int width = QFontMetrics(painter.font()).horizontalAdvance(fragment);
    if (changed && wordBg.isValid())
        painter.fillRect(*x, top, width, height, wordBg);
    painter.setPen(color);
    painter.drawText(*x, baseline, fragment);
    *x += width;
}

QFont pieceFont(const QFont &base, SynKind kind)
{
    QFont font = base;
    font.setBold(kind == SynKind::Strong);
    font.setItalic(kind == SynKind::Emph);
    font.setStrikeOut(kind == SynKind::Strike);
    return font;
}

QColor pieceColor(SynKind kind, const QColor &plain)
{
    if (kind == SynKind::Plain || kind == SynKind::Strong || kind == SynKind::Emph || kind == SynKind::Strike)
        return plain;
    return synColor(kind);
}

void paintPieces(QPainter &painter, int x, int top, int lineH, const QString &text, const QList<Piece> &pieces,
                 const QColor &plain, const QColor &wordBg, int *drawX, int *baseline)
{
    const QFont base = painter.font();
    const QFontMetrics metrics(base);
    bool lined = false;
    for (const Piece &piece : pieces) {
        if (piece.newLine) {
            if (lined)
                top += lineH;
            lined = true;
            *drawX = x;
            *baseline = top + (lineH - metrics.height()) / 2 + metrics.ascent();
        }
        if (piece.end <= piece.start)
            continue;
        painter.setFont(pieceFont(base, piece.kind));
        paintPiece(painter, drawX, *baseline, top, lineH, text.mid(piece.start, piece.end - piece.start),
                   pieceColor(piece.kind, plain), piece.changed, wordBg);
    }
}

} // namespace

QList<WordSpan> shownWords(const QList<WordSpan> &words, int size)
{
    QList<WordSpan> out;
    for (WordSpan span : words) {
        if (span.start >= size)
            break;
        span.end = qMin(span.end, size);
        if (span.end > span.start)
            out.append(span);
    }
    return out;
}

QList<SynSpan> shownSyn(const QList<SynSpan> &syn, int size)
{
    QList<SynSpan> out;
    for (SynSpan span : syn) {
        if (span.start >= size)
            break;
        span.end = qMin(span.end, size);
        if (span.end > span.start)
            out.append(span);
    }
    return out;
}

void paintCode(QPainter &painter, int x, int top, int lineH, const QString &text, const QList<Piece> &pieces,
               const QColor &plain, const QColor &wordBg)
{
    const QFont base = painter.font();
    int baseline = top;
    int drawX = x;
    painter.setFont(base);
    paintPieces(painter, x, top, lineH, text, pieces, plain, wordBg, &drawX, &baseline);
    if (!pieces.isEmpty() && pieces.last().end < text.size())
        painter.drawText(drawX, baseline, QStringLiteral(" …"));
    painter.setFont(base);
}
