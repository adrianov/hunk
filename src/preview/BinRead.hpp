// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QFont>
#include <QRect>
#include <QString>

class QPainter;

// A binary file that is not shown as a picture.
bool binaryNote(const FileDiff &file);

struct BinSide {
    QString kind;
    qint64 bytes = -1;
};

struct BinSides {
    BinSide left;
    BinSide right;
    bool pair = false;
    bool oldOnly = false;
};

// Identify each side off the UI thread. An empty revision reads the worktree.
BinSides readBins(const FileDiff &file, const QString &root, const QString &leftRev, const QString &rightRev);
QString binSize(qint64 bytes);
QString binCaption(const BinSide &side);
// Size for the file heading. Both sides when they differ.
QString binInfo(const BinSides &bins);
int binBandHeight(const BinSides &bins, int split, int viewW, const QFont &font, int rowH);
void paintBinBand(QPainter *painter, const QRect &rect, int split, const BinSides &bins, const QFont &font,
                  int inset = 0);
