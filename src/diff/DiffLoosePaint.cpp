// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "DiffFold.hpp"
#include "ReviewNote.hpp"

#include <QPainter>

namespace {

SideStyle leftStyle(RowKind kind)
{
    if (kind == RowKind::Add)
        return SideStyle::Empty;
    if (kind == RowKind::Del || kind == RowKind::Mod)
        return SideStyle::Del;
    return SideStyle::Plain;
}

SideStyle rightStyle(RowKind kind)
{
    if (kind == RowKind::Del)
        return SideStyle::Empty;
    if (kind == RowKind::Add || kind == RowKind::Mod)
        return SideStyle::Add;
    return SideStyle::Plain;
}

QString foldText(int count)
{
    if (count == 1)
        return QStringLiteral("Show 1 unchanged line");
    return QStringLiteral("Show %1 unchanged lines").arg(count);
}

void paintFoldRule(QPainter &painter, const QRect &rect)
{
    painter.setPen(kLine);
    painter.drawLine(rect.topLeft(), rect.topRight());
    painter.drawLine(rect.bottomLeft(), rect.bottomRight());
}

void paintFoldEdges(QPainter &painter, const QRect &rect, int count)
{
    paintFoldRule(painter, rect);
    painter.setPen(kFile);
    if (count <= kFoldStep)
        return;
    const QString down = QStringLiteral("↓ %1").arg(kFoldStep);
    const QString up = QStringLiteral("%1 ↑").arg(kFoldStep);
    painter.drawText(rect.adjusted(8, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, down);
    painter.drawText(rect.adjusted(0, 0, -8, 0), Qt::AlignVCenter | Qt::AlignRight, up);
}

void paintFoldBar(QPainter &painter, const QFont &font, const QRect &rect, int count)
{
    QColor tint = kAccent;
    tint.setAlpha(24);
    painter.fillRect(rect, kBg);
    painter.fillRect(rect, tint);
    painter.setFont(font);
    painter.setPen(kFile);
    painter.drawText(rect.adjusted(kFoldEdge, 0, -kFoldEdge, 0), Qt::AlignCenter, foldText(count));
    paintFoldEdges(painter, rect, count);
}

void paintSplit(QPainter &painter, int split, int y, int h)
{
    painter.setPen(kLine);
    painter.drawLine(split, y, split, y + h);
}

} // namespace

void DiffCanvas::paintLoose(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    const DiffRow &row = file.rows.at(band.row);
    const QString path = file.path();
    int x = 0;
    int width = viewW;
    paneRect(band, viewW, &x, &width);
    const bool old = band.old;
    const int number = old ? row.leftNum : row.rightNum;
    const bool note = number > 0 && m_notes.contains(noteKey(path, old, number));
    paintOneSide(painter, x, width, old ? leftStyle(row.kind) : rightStyle(row.kind), row.heat,
                 old ? row.leftText : row.rightText, number, old ? row.leftPiece : row.rightPiece, note, band.y, band.h,
                 band.file, band.row, old, path);
    paintSplit(painter, pairSplit(viewW), band.y, band.h);
    paintSelection(painter, band, viewW);
}

void DiffCanvas::paintFold(QPainter &painter, const Band &band, int viewW)
{
    int x = 0;
    int width = viewW;
    paneRect(band, viewW, &x, &width);
    paintFoldBar(painter, font(), QRect(x, band.y, width, band.h), band.end - band.row + 1);
    if (band.split)
        paintSplit(painter, pairSplit(viewW), band.y, band.h);
}

void DiffCanvas::paintPad(QPainter &painter, const Band &band, int viewW)
{
    int x = 0;
    int width = viewW;
    paneRect(band, viewW, &x, &width);
    painter.fillRect(x, band.y, width, band.h, kBg);
    paintSplit(painter, pairSplit(viewW), band.y, band.h);
}
