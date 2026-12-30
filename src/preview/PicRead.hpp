// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QImage>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QSize>

class QPainter;

// A png, jpg, gif, webp, avif, svg, or other picture the app can read.
bool imageFile(const FileDiff &file);

// The same check for a bare path, like a wiki embed target.
bool imageKnown(const QString &path);

struct PicSides {
    QPixmap left;
    QPixmap right;
    QSize leftPx;
    QSize rightPx;
    qint64 leftBytes = -1;
    qint64 rightBytes = -1;
    bool pair = false;
    bool oldOnly = false;
};

// Bytes and decoded images. Safe to build off the UI thread. An empty revision reads the worktree.
struct PicRaw {
    QImage left;
    QImage right;
    qint64 leftBytes = -1;
    qint64 rightBytes = -1;
    bool pair = false;
    bool oldOnly = false;
};

PicRaw readPics(const FileDiff &file, const QString &root, const QString &leftRev, const QString &rightRev);
// Pixmaps for the diff. Call this on the UI thread.
PicSides showPics(const PicRaw &raw, qreal ratio);
// Height of the picture band for the current pane widths. 0 when nothing loaded.
int picBandHeight(const PicSides &pics, int split, int viewW);
// True when a side is wider than its pane, so full size would show more of it.
bool picCanZoom(const PicSides &pics, int split, int viewW);
// Native size of the pictures. A pair stacks the old image above the new one.
QSize picFullSize(const PicSides &pics);
// Width, height, and locale file size for the heading. Both sides when they differ.
QString picInfo(const PicSides &pics);
void paintPicBand(QPainter *painter, const QRect &rect, int split, const PicSides &pics, int inset = 0);
void paintPicFull(QPainter *painter, const QPoint &origin, const PicSides &pics);
// Left or right half of a split band. A split of 0 leaves the whole rect on the right.
QRect halfRect(const QRect &rect, int split, bool left);
// Center line between the two panes of a split band.
void paintCut(QPainter *painter, const QRect &rect, int split);
