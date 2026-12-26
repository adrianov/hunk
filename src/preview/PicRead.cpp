// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicRead.hpp"

#include "DiffColors.hpp"

#include <QPainter>

namespace {

QSize nativeSize(const QPixmap &pix)
{
    return pix.isNull() ? QSize() : pix.deviceIndependentSize().toSize();
}

int fitHeight(const QPixmap &pix, int width)
{
    const QSize nat = nativeSize(pix);
    if (nat.width() < 1)
        return 1;
    const int drawn = qMin(width, nat.width());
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
    const int wide = qMin(pane.width(), nativeSize(pix).width());
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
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

void addNative(QSize *size, const QPixmap &pix)
{
    const QSize nat = nativeSize(pix);
    size->setWidth(qMax(size->width(), nat.width()));
    size->setHeight(size->height() + nat.height());
}

int drawNative(QPainter &painter, const QPoint &origin, const QPixmap &pix)
{
    const QSize nat = nativeSize(pix);
    if (nat.isEmpty())
        return 0;
    painter.drawPixmap(QRect(origin, nat), pix);
    return nat.height();
}

bool widerThan(const QPixmap &pix, int paneW)
{
    return paneW > 0 && nativeSize(pix).width() > paneW;
}

} // namespace

QRect halfRect(const QRect &rect, int split, bool left)
{
    const int x = left ? rect.left() : rect.left() + split;
    const int wide = left ? split : qMax(0, rect.width() - split);
    return QRect(x, rect.top(), wide, rect.height());
}

void paintCut(QPainter *painter, const QRect &rect, int split)
{
    if (split <= 0 || split >= rect.width())
        return;
    painter->setPen(kLine);
    painter->drawLine(rect.left() + split, rect.top(), rect.left() + split, rect.bottom());
}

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

bool picCanZoom(const PicSides &pics, int split, int viewW)
{
    const int leftW = split > 0 ? split : viewW;
    if (pics.oldOnly)
        return widerThan(pics.left, leftW);
    if (pics.pair)
        return widerThan(pics.left, leftW) || widerThan(pics.right, qMax(0, viewW - split));
    return widerThan(pics.right, viewW);
}

void paintPicBand(QPainter *painter, const QRect &rect, int split, const PicSides &pics)
{
    painter->fillRect(rect, kBg);
    if (pics.pair || pics.oldOnly)
        drawSide(*painter, halfRect(rect, split, true), pics.left);
    if (!pics.oldOnly)
        drawSide(*painter, halfRect(rect, split, false), pics.right);
    paintCut(painter, rect, split);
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

QSize picFullSize(const PicSides &pics)
{
    QSize size(0, 0);
    if (pics.pair || pics.oldOnly)
        addNative(&size, pics.left);
    if (!pics.oldOnly)
        addNative(&size, pics.right);
    return size;
}

void paintPicFull(QPainter *painter, const QPoint &origin, const PicSides &pics)
{
    int y = origin.y();
    if (pics.pair || pics.oldOnly)
        y += drawNative(*painter, QPoint(origin.x(), y), pics.left);
    if (!pics.oldOnly)
        drawNative(*painter, QPoint(origin.x(), y), pics.right);
}
