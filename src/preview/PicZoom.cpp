// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicZoom.hpp"

#include "DiffColors.hpp"

#include <QAction>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QScrollBar>

namespace {

void drawGlass(QPainter &painter)
{
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(20, 20, 20), 2.4));
    painter.setBrush(QColor(255, 255, 255, 210));
    painter.drawEllipse(QPointF(13, 13), 8, 8);
    painter.drawLine(QPointF(19, 19), QPointF(27, 27));
}

QPixmap glassPix(bool plus)
{
    const qreal dpr = qGuiApp ? qGuiApp->devicePixelRatio() : 1;
    QPixmap pix(qRound(32 * dpr), qRound(32 * dpr));
    pix.setDevicePixelRatio(dpr);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    drawGlass(painter);
    painter.drawLine(QPointF(9, 13), QPointF(17, 13));
    if (plus)
        painter.drawLine(QPointF(13, 9), QPointF(13, 17));
    return pix;
}

} // namespace

QCursor picZoomCursor(bool grow)
{
    static const QCursor in(glassPix(true), 13, 13);
    static const QCursor out(glassPix(false), 13, 13);
    return grow ? in : out;
}

PicZoom::PicZoom(QWidget *parent)
    : QAbstractScrollArea(parent)
{
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    horizontalScrollBar()->setSingleStep(20);
    verticalScrollBar()->setSingleStep(20);
    viewport()->setAutoFillBackground(false);
    viewport()->setCursor(picZoomCursor(false));
    hide();
}

void PicZoom::showPics(const PicSides &pics)
{
    m_pics = pics;
    horizontalScrollBar()->setValue(0);
    verticalScrollBar()->setValue(0);
    syncScroll();
    viewport()->update();
}

namespace {

void fitBar(QScrollBar *bar, int full, int view)
{
    bar->setRange(0, qMax(0, full - view));
    bar->setPageStep(view);
}

} // namespace

void PicZoom::syncScroll()
{
    const QSize full = picFullSize(m_pics);
    fitBar(horizontalScrollBar(), full.width(), viewport()->width());
    fitBar(verticalScrollBar(), full.height(), viewport()->height());
}

QPoint PicZoom::picOrigin() const
{
    const QSize full = picFullSize(m_pics);
    const QSize view = viewport()->size();
    const int x = full.width() < view.width() ? (view.width() - full.width()) / 2 : 0;
    const int y = full.height() < view.height() ? (view.height() - full.height()) / 2 : 0;
    return QPoint(x, y);
}

void PicZoom::closeZoom()
{
    hide();
    if (closed)
        closed();
}

void PicZoom::paintEvent(QPaintEvent *)
{
    QPainter painter(viewport());
    painter.fillRect(viewport()->rect(), kBg);
    painter.translate(-horizontalScrollBar()->value(), -verticalScrollBar()->value());
    paintPicFull(&painter, picOrigin(), m_pics);
}

void PicZoom::resizeEvent(QResizeEvent *event)
{
    QAbstractScrollArea::resizeEvent(event);
    syncScroll();
}

void PicZoom::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        closeZoom();
        return;
    }
    QAbstractScrollArea::keyPressEvent(event);
}

void PicZoom::mousePressEvent(QMouseEvent *event)
{
    m_press = event->position().toPoint();
    QAbstractScrollArea::mousePressEvent(event);
}

void PicZoom::mouseReleaseEvent(QMouseEvent *event)
{
    QAbstractScrollArea::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && (event->position().toPoint() - m_press).manhattanLength() < 4)
        closeZoom();
}

void PicZoom::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    QAction *fit = menu.addAction(QStringLiteral("Fit Picture"));
    if (menu.exec(event->globalPos()) == fit)
        closeZoom();
    event->accept();
}

void PicZoom::scrollContentsBy(int dx, int dy)
{
    QAbstractScrollArea::scrollContentsBy(dx, dy);
    viewport()->update();
}
