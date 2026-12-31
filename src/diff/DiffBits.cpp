// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"

#include <QImage>
#include <QPainter>
#include <QRegion>
#include <QScrollBar>

void DiffCanvas::resetBits()
{
    const qreal dpr = viewport()->devicePixelRatioF();
    m_bits = QImage(viewport()->size() * dpr, QImage::Format_RGB32);
    m_bits.setDevicePixelRatio(dpr);
    m_bits.fill(kBg);
    m_bitsY = -1;
}

void DiffCanvas::paintBits(const QRect &rect)
{
    QPainter painter(&m_bits);
    painter.setFont(font());
    painter.setClipRect(rect);
    painter.fillRect(rect, kBg);
    paintDoc(painter, QRegion(rect));
}

// A scroll re-renders the whole cache: a pending repaint (new blame, reheat, a theme touch)
// can collapse into the scroll's exposed strip, so blitting the kept region would show stale pixels.
void DiffCanvas::scrollBits()
{
    paintBits(viewport()->rect());
}

bool bitsStale(const QImage &bits, const QWidget *view)
{
    const qreal dpr = view->devicePixelRatioF();
    return bits.size() != view->size() * dpr || bits.devicePixelRatio() != dpr;
}

// The band's slice of the canvas's own paint cache, painting the band into the cache
// first: the live views cover the band, so a repaint of the covered rect never
// reaches paintContents, and a widget grab would composite the views the curtain
// exists to cover.
QPixmap DiffCanvas::mdBitsSlice(const QRect &band)
{
    if (bitsStale(m_bits, viewport()))
        resetBits();
    paintBits(band);
    const qreal dpr = m_bits.devicePixelRatio();
    QImage slice = m_bits.copy(QRect(band.topLeft() * dpr, band.size() * dpr));
    slice.setDevicePixelRatio(dpr);
    return QPixmap::fromImage(slice);
}

void DiffCanvas::syncBits(const QRegion &dirty)
{
    if (bitsStale(m_bits, viewport()))
        resetBits();
    const int scrollY = verticalScrollBar()->value();
    if (scrollY != m_bitsY)
        scrollBits();
    else if (dirty.isEmpty())
        paintBits(viewport()->rect());
    else {
        for (const QRect &rect : dirty)
            paintBits(rect);
    }
    m_bitsY = scrollY;
}

QString canvasNotice(const QString &message, bool files, bool bands);

bool DiffCanvas::paintNotice()
{
    const QString notice = canvasNotice(m_message, !m_doc.files.isEmpty(), !m_bands.isEmpty());
    if (notice.isEmpty())
        return false;
    const QRect box = viewport()->rect();
    QPainter painter(viewport());
    painter.fillRect(box, kBg);
    painter.setPen(kMuted);
    painter.setFont(font());
    painter.drawText(box.adjusted(24, 24, -24, -24), Qt::AlignCenter | Qt::TextWordWrap, notice);
    m_bitsY = -1;
    return true;
}

void DiffCanvas::wrapPaint()
{
    const int keep = verticalScrollBar()->value();
    if (!wrapShown(keep))
        return;
    // Wrapping one file's rows relayouts the whole feed, so anything above the viewport
    // moves with it. Follow the file under the scroll pixel instead of keeping the
    // numeric value, or a lazy load next to the opened file drags it out of view.
    int end = 0;
    int oldTop = -1;
    const int wasFile = fileAt(keep);
    if (wasFile >= 0) {
        const int start = fileBands(wasFile, &end);
        if (start < m_bands.size())
            oldTop = m_bands.at(start).y;
    }
    layBands();
    if (oldTop < 0)
        return;
    const int start = fileBands(wasFile, &end);
    if (start >= m_bands.size())
        return;
    const int newTop = m_bands.at(start).y;
    if (newTop != oldTop)
        verticalScrollBar()->setValue(keep + newTop - oldTop);
}

void DiffCanvas::paintContents(const QRegion &dirty)
{
    if (paintNotice())
        return;
    layShown();
    wrapPaint();
    syncBits(dirty.isEmpty() ? QRegion(viewport()->rect()) : dirty);
    QPainter painter(viewport());
    painter.drawImage(0, 0, m_bits);
    paintSticky(painter, verticalScrollBar()->value(), QRegion(viewport()->rect()));
}
