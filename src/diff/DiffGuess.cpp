// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffDetail.hpp"

namespace {

int paneText(int pane, int gutter)
{
    const int width = pane - gutter - 16;
    return width > 0 ? width : 1;
}

int guessLines(const QString &text, int chars)
{
    if (text.isEmpty())
        return 1;
    return (int(text.size()) + chars - 1) / chars;
}

} // namespace

bool DiffCanvas::rowReady(int fileIndex, const DiffRow &row) const
{
    return m_wrapW.value(fileIndex) == m_viewW && (!row.leftPiece.isEmpty() || !row.rightPiece.isEmpty());
}

int DiffCanvas::guessHigh(const DiffRow &row, bool single, const QString &path) const
{
    const int width = m_viewW > 0 ? m_viewW : qMax(1, viewport()->width());
    const int pane = single ? width : pairSplit(width);
    const int chars = qMax(1, paneText(pane, sideMargin(path)) / qMax(1, m_digitW));
    const int right = guessLines(shownLine(row.rightText), chars);
    const int lines = single ? right : qMax(guessLines(shownLine(row.leftText), chars), right);
    return lines * m_rowH;
}

int DiffCanvas::guessSide(const DiffRow &row, bool old, const QString &path) const
{
    const int width = m_viewW > 0 ? m_viewW : qMax(1, viewport()->width());
    const int chars = qMax(1, paneText(pairSplit(width), sideMargin(path)) / qMax(1, m_digitW));
    return guessLines(shownLine(old ? row.leftText : row.rightText), chars) * m_rowH;
}

int DiffCanvas::shownHigh(const Band &band) const
{
    const FileDiff &file = m_doc.files.at(band.file);
    const DiffRow &row = file.rows.at(band.row);
    return band.split ? sideHigh(row, band.old) : rowHeight(row, file.singlePane());
}

bool DiffCanvas::wrapShown(int scrollY)
{
    const int viewH = viewport()->height();
    bool changed = false;
    for (const Band &band : m_bands) {
        if (band.kind != Band::Row || band.file < 0 || band.file >= m_doc.files.size())
            continue;
        if (band.y + band.h < scrollY || band.y > scrollY + viewH)
            continue;
        const FileDiff &file = m_doc.files.at(band.file);
        ensureRow(band.file, band.row, file.singlePane() && !band.split);
        if (shownHigh(band) != band.h)
            changed = true;
    }
    return changed;
}
