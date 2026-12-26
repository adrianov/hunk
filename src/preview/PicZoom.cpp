// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicZoom.hpp"

#include "DiffColors.hpp"

#include <QAction>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QScrollBar>

PicZoom::PicZoom(QWidget *parent)
    : QAbstractScrollArea(parent)
{
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    viewport()->setAutoFillBackground(false);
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
