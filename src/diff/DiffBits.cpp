// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"

#include <QImage>
#include <QPainter>
#include <QRegion>
#include <QScrollBar>

#include <cstring>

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

void DiffCanvas::shiftBits(int shift)
{
    const int dy = qRound(shift * m_bits.devicePixelRatio());
    const int rows = m_bits.height() - qAbs(dy);
    if (dy == 0 || rows <= 0)
        return;
    const int from = dy < 0 ? -dy : 0;
    const int to = dy > 0 ? dy : 0;
    std::memmove(m_bits.scanLine(to), m_bits.scanLine(from), size_t(rows) * size_t(m_bits.bytesPerLine()));
}

QRect scrollGap(int shift, int viewW, int viewH)
{
    return QRect(0, shift < 0 ? viewH + shift : 0, viewW, qAbs(shift));
}

void DiffCanvas::paintMoved(int shift)
{
    shiftBits(shift);
    paintBits(scrollGap(shift, viewport()->width(), viewport()->height()));
}

void DiffCanvas::scrollBits(int scrollY)
{
    if (m_bitsY < 0 || qAbs(scrollY - m_bitsY) >= viewport()->height())
        paintBits(viewport()->rect());
    else
        paintMoved(m_bitsY - scrollY);
}

bool bitsStale(const QImage &bits, const QWidget *view)
{
    const qreal dpr = view->devicePixelRatioF();
    return bits.size() != view->size() * dpr || bits.devicePixelRatio() != dpr;
}

void DiffCanvas::syncBits(const QRegion &dirty)
{
    if (bitsStale(m_bits, viewport()))
        resetBits();
    const int scrollY = verticalScrollBar()->value();
    if (scrollY != m_bitsY)
        scrollBits(scrollY);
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

void DiffCanvas::paintContents(const QRegion &dirty)
{
    if (paintNotice())
        return;
    syncBits(dirty.isEmpty() ? QRegion(viewport()->rect()) : dirty);
    QPainter painter(viewport());
    painter.drawImage(0, 0, m_bits);
    paintSticky(painter, verticalScrollBar()->value(), QRegion(viewport()->rect()));
}

void DiffCanvas::updateHover(int file, int row)
{
    if (file < 0 || row < 0)
        return;
    const int scrollY = verticalScrollBar()->value();
    for (const Band &band : m_bands) {
        if (band.kind == Band::Row && band.file == file && band.row == row)
            viewport()->update(0, band.y - scrollY, viewport()->width(), band.h);
    }
}
