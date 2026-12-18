// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicRead.hpp"

#include "DiffColors.hpp"

#include <QPainter>

namespace {

int fitHeight(const QPixmap &pix, int width)
{
    const QSize nat = pix.deviceIndependentSize().toSize();
    if (nat.width() < 1)
        return 1;
    const int drawn = qMin(qMax(1, width), nat.width());
    return qMax(1, nat.height() * drawn / nat.width());
}

int drawnHeight(const QPixmap &pix, int width)
{
    if (pix.isNull() || width < 1)
        return 0;
    return fitHeight(pix, width);
}

QString picSize(const QSize &px)
{
    if (px.isEmpty())
        return {};
    return QString::number(px.width()) + QStringLiteral("×") + QString::number(px.height());
}

void drawPix(QPainter &painter, const QRect &pane, const QPixmap &pix)
{
    const int high = fitHeight(pix, pane.width());
    const int wide = qMin(pane.width(), pix.deviceIndependentSize().toSize().width());
    painter.drawPixmap(QRect(pane.left(), pane.top(), wide, high), pix);
}

void drawSide(QPainter &painter, const QRect &pane, const QPixmap &pix)
{
    if (pane.width() < 1)
        return;
    if (pix.isNull()) {
        painter.setPen(kMuted);
        painter.drawText(pane, Qt::AlignCenter, QStringLiteral("No picture"));
        return;
    }
    drawPix(painter, pane, pix);
}

QRect halfRect(const QRect &rect, int split, bool left)
{
    const int x = left ? rect.left() : rect.left() + split;
    const int wide = left ? split : qMax(0, rect.width() - split);
    return QRect(x, rect.top(), wide, rect.height());
}

} // namespace

int picBandHeight(const PicSides &pics, int split, int viewW)
{
    const int rightW = qMax(0, viewW - split);
    int high = 0;
    if (pics.pair || pics.oldOnly)
        high = qMax(high, drawnHeight(pics.left, split));
    if (!pics.oldOnly)
        high = qMax(high, drawnHeight(pics.right, rightW));
    return high;
}

void paintPicBand(QPainter *painter, const QRect &rect, int split, const PicSides &pics)
{
    painter->fillRect(rect, kBg);
    if (pics.pair || pics.oldOnly)
        drawSide(*painter, halfRect(rect, split, true), pics.left);
    if (!pics.oldOnly)
        drawSide(*painter, halfRect(rect, split, false), pics.right);
    if (split > 0 && split < rect.width()) {
        painter->setPen(kLine);
        painter->drawLine(rect.left() + split, rect.top(), rect.left() + split, rect.bottom());
    }
}

QString picInfo(const PicSides &pics)
{
    const QString left = picSize(pics.leftPx);
    const QString right = picSize(pics.rightPx);
    if (left.isEmpty())
        return right;
    if (right.isEmpty() || left == right)
        return left;
    return left + QStringLiteral(" → ") + right;
}
