// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "PicRead.hpp"

#include <QAbstractScrollArea>
#include <QCursor>
#include <QPoint>

#include <functional>

QCursor picZoomCursor(bool grow);

// Native-size picture over the diff. Escape, a click, or Fit Picture closes it.
class PicZoom : public QAbstractScrollArea {
public:
    explicit PicZoom(QWidget *parent = nullptr);

    void showPics(const PicSides &pics);
    std::function<void()> closed;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void scrollContentsBy(int dx, int dy) override;

private:
    void syncScroll();
    void closeZoom();
    QPoint picOrigin() const;

    PicSides m_pics;
    QPoint m_press;
};
