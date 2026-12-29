// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "MdRead.hpp"

#include <QScrollBar>

namespace {

constexpr int kRenderedHigh = 320;

} // namespace

bool DiffCanvas::renderedFile(int file) const
{
    return m_rendered && file >= 0 && file < m_doc.files.size() && markdownFile(m_doc.files.at(file));
}

int DiffCanvas::renderedHigh(int file) const
{
    return qMax(m_rowH, m_mdHigh.value(file, kRenderedHigh));
}

void DiffCanvas::setRendered(bool on)
{
    if (m_rendered == on)
        return;
    m_rendered = on;
    rebuild();
}

void DiffCanvas::setRenderedHigh(int file, int high)
{
    if (!renderedFile(file) || renderedHigh(file) == qMax(m_rowH, high))
        return;
    m_mdHigh.insert(file, high);
    const int y = scrollTop();
    relayoutFile(file);
    setScrollTop(y);
    publishLayout();
}

void DiffCanvas::shiftRendered(int file)
{
    QHash<int, int> next;
    for (auto it = m_mdHigh.cbegin(); it != m_mdHigh.cend(); ++it) {
        if (it.key() == file)
            continue;
        next.insert(it.key() > file ? it.key() - 1 : it.key(), it.value());
    }
    m_mdHigh.swap(next);
}

namespace {

bool renderedSide(const FileDiff &file, bool left)
{
    if (file.removed)
        return left;
    return !file.singlePane() || !left;
}

QRect renderedRect(const FileDiff &file, const QRect &band, int viewW, int split, bool left)
{
    if (file.removed || file.singlePane())
        return band;
    if (left)
        return QRect(band.x(), band.y(), split, band.height());
    return QRect(split, band.y(), viewW - split, band.height());
}

} // namespace

QRect DiffCanvas::renderedBand(int file) const
{
    for (const Band &band : m_bands) {
        if (band.file == file && band.kind == Band::Note)
            return QRect(0, band.y - verticalScrollBar()->value(), viewport()->width(), band.h);
    }
    return {};
}

bool DiffCanvas::renderedPane(int file, bool left, QRect *pane) const
{
    if (!renderedFile(file) || !pane || !renderedSide(m_doc.files.at(file), left))
        return false;
    const QRect full = renderedBand(file);
    if (full.isEmpty())
        return false;
    *pane = renderedRect(m_doc.files.at(file), full, full.width(), pairSplit(full.width()), left);
    return pane->width() > 0 && pane->height() > 0;
}
