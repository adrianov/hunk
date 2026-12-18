// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QImage>
#include <QPixmap>
#include <QRect>
#include <QSize>

class QPainter;

// A png, jpg, gif, webp, or other picture Qt can read.
bool imageFile(const FileDiff &file);

struct PicSides {
    QPixmap left;
    QPixmap right;
    QSize leftPx;
    QSize rightPx;
    bool pair = false;
    bool oldOnly = false;
};

// Bytes and decoded images. Safe to build off the UI thread. An empty revision reads the worktree.
struct PicRaw {
    QImage left;
    QImage right;
    bool pair = false;
    bool oldOnly = false;
};

PicRaw readPics(const FileDiff &file, const QString &root, const QString &leftRev, const QString &rightRev);
// Pixmaps for the diff. Call this on the UI thread.
PicSides showPics(const PicRaw &raw, qreal ratio);
// Height of the picture band for the current pane widths. 0 when nothing loaded.
int picBandHeight(const PicSides &pics, int split, int viewW);
// Width and height for the file heading. Both sides when they differ.
QString picInfo(const PicSides &pics);
void paintPicBand(QPainter *painter, const QRect &rect, int split, const PicSides &pics);
