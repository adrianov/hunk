// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "MdGrab.hpp"

#include <QPainter>

namespace {

void paintShot(QPainter &painter, const QRect &pane, const QImage &image)
{
    if (image.isNull())
        return;
    painter.save();
    painter.setClipRect(pane);
    painter.drawImage(pane.topLeft(), image);
    painter.restore();
}

void paintMdWait(QPainter &painter, const QRect &band)
{
    painter.setPen(kMuted);
    painter.drawText(band.adjusted(12, 0, -16, 0), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("Loading…"));
}

void paintMdPair(QPainter &painter, const QRect &band, const MdShot &shot, int split)
{
    paintShot(painter, QRect(band.x(), band.y(), split, band.height()), shot.left);
    paintShot(painter, QRect(split, band.y(), band.width() - split, band.height()), shot.right);
    painter.setPen(kLine);
    painter.drawLine(split, band.y(), split, band.bottom());
}

void paintMdShot(QPainter &painter, const QRect &band, const FileDiff &file, const MdShot &shot, int split)
{
    if (file.removed || file.singlePane())
        paintShot(painter, band, file.removed ? shot.left : shot.right);
    else
        paintMdPair(painter, band, shot, split);
}

} // namespace

void DiffCanvas::paintRendered(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    armMd(band.file);
    const QRect box(0, band.y, viewW, band.h);
    painter.fillRect(box, kBg);
    painter.setFont(font());
    const QString key = mdKey(band.file);
    if (!m_mdBy.contains(key))
        paintMdWait(painter, box);
    else
        paintMdShot(painter, box, file, m_mdBy.value(key), pairSplit(viewW));
}
