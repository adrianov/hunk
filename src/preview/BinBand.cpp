// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "BinRead.hpp"
#include "DiffColors.hpp"
#include "PicRead.hpp"

#include <QFontMetrics>
#include <QPainter>
#include <QPointer>
#include <QStringList>
#include <QThreadPool>

namespace {

int captionHigh(const QString &text, int width, const QFont &font, int rowH)
{
    if (width < 24)
        return rowH;
    const QFontMetrics metrics(font);
    const QRect bound = metrics.boundingRect(QRect(0, 0, width - 24, 4000), Qt::TextWordWrap, text);
    return qMax(rowH, bound.height() + 8);
}

void paintCaption(QPainter &painter, const QRect &pane, const QString &text, const QFont &font)
{
    if (pane.width() < 1)
        return;
    painter.setPen(kMuted);
    painter.setFont(font);
    painter.drawText(pane.adjusted(12, 4, -12, -4), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, text);
}

int sideSplit(const BinSides &bins, int split)
{
    return bins.pair || bins.oldOnly ? split : 0;
}

} // namespace

int binBandHeight(const BinSides &bins, int split, int viewW, const QFont &font, int rowH)
{
    const int rightW = qMax(0, viewW - split);
    int high = 0;
    if (bins.pair || bins.oldOnly)
        high = qMax(high, captionHigh(binCaption(bins.left), split, font, rowH));
    if (!bins.oldOnly)
        high = qMax(high, captionHigh(binCaption(bins.right), bins.pair || bins.oldOnly ? rightW : viewW, font, rowH));
    return high;
}

void paintBinBand(QPainter *painter, const QRect &rect, int split, const BinSides &bins, const QFont &font)
{
    painter->fillRect(rect, kBg);
    const int cut = sideSplit(bins, split);
    if (bins.pair || bins.oldOnly)
        paintCaption(*painter, halfRect(rect, cut, true), binCaption(bins.left), font);
    if (!bins.oldOnly)
        paintCaption(*painter, halfRect(rect, cut, false), binCaption(bins.right), font);
    paintCut(painter, rect, cut);
}

void DiffCanvas::armBin(int fileIndex)
{
    const QString key = picKey(fileIndex);
    if (m_binBy.contains(key) || m_binWait.contains(key))
        return;
    m_binWait.insert(key);
    const FileDiff file = m_doc.files.at(fileIndex);
    const QString root = m_root;
    const QString left = m_leftRev;
    const QString right = m_rightRev;
    QPointer<DiffCanvas> alive(this);
    QThreadPool::globalInstance()->start([alive, file, root, left, right, key] {
        const BinSides bins = readBins(file, root, left, right);
        if (!alive)
            return;
        QMetaObject::invokeMethod(
            alive.data(),
            [alive, bins, key] {
                if (alive)
                    alive->takeBin(key, bins);
            },
            Qt::QueuedConnection);
    });
}

void DiffCanvas::takeBin(const QString &key, const BinSides &bins)
{
    m_binWait.remove(key);
    const int fileIndex = picIndex(key);
    if (fileIndex < 0)
        return;
    m_binBy.insert(key, bins);
    const int y = scrollTop();
    relayoutFile(fileIndex);
    setScrollTop(y);
    publishLayout();
}

QString DiffCanvas::binNote(int fileIndex)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    const QString when = file.modifiedText();
    const QString key = picKey(fileIndex);
    if (!binaryNote(file) || !m_binBy.contains(key))
        return when;
    const QString size = binInfo(m_binBy.value(key));
    if (size.isEmpty())
        return when;
    if (when.isEmpty())
        return size;
    return size + QStringLiteral("  ") + when;
}

int DiffCanvas::binHigh(int fileIndex)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    armBin(fileIndex);
    const QString key = picKey(fileIndex);
    if (!m_binBy.contains(key))
        return m_rowH;
    const int wide = qMax(1, m_viewW);
    return binBandHeight(m_binBy.value(key), picSplit(file, wide), wide, font(), m_rowH);
}

bool DiffCanvas::paintBin(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    if (!binaryNote(file))
        return false;
    const QString key = picKey(band.file);
    if (!m_binBy.contains(key))
        return false;
    paintBinBand(&painter, QRect(0, band.y, viewW, band.h), picSplit(file, viewW), m_binBy.value(key), font());
    return true;
}
