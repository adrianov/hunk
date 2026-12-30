// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "Syntax.hpp"

namespace {

void collectPaths(const QSet<QString> &from, const QSet<QString> &other, QSet<QString> *paths)
{
    for (const QString &key : from) {
        if (!other.contains(key))
            paths->insert(key.section(QLatin1Char('\n'), 0, 0));
    }
}

} // namespace

void DiffCanvas::ensureRow(int fileIndex, int rowIndex, bool single)
{
    highlightFile(&m_doc.files[fileIndex]);
    DiffRow &row = m_doc.files[fileIndex].rows[rowIndex];
    if (m_wrapW.value(fileIndex) == m_viewW && (!row.leftPiece.isEmpty() || !row.rightPiece.isEmpty()))
        return;
    wrapRow(&row, single, fileIndex);
    m_wrapW[fileIndex] = m_viewW;
}

void DiffCanvas::applyNotePaths(const QSet<QString> &keys)
{
    QSet<QString> paths;
    collectPaths(m_notes, keys, &paths);
    collectPaths(keys, m_notes, &paths);
    m_notes = keys;
    for (int fileIndex = 0; fileIndex < m_doc.files.size(); ++fileIndex) {
        if (paths.contains(m_doc.files.at(fileIndex).path()))
            relayoutFile(fileIndex);
    }
    publishLayout();
}

void DiffCanvas::setNoteKeys(const QSet<QString> &keys)
{
    if (m_notes == keys)
        return;
    if (m_doc.files.isEmpty()) {
        m_notes = keys;
        viewport()->update();
        return;
    }
    applyNotePaths(keys);
}

void DiffCanvas::dropPieces()
{
    for (FileDiff &file : m_doc.files) {
        for (DiffRow &row : file.rows) {
            row.leftPiece.clear();
            row.rightPiece.clear();
        }
    }
}

// Line pieces depend on each pane's width. Drop them when that width changes.
void DiffCanvas::prepareWidth()
{
    if (!layoutStale())
        return;
    const int width = qMax(1, viewport()->width());
    dropPieces();
    m_viewW = width;
    m_splitW = pairSplit(width);
    m_blameLaid = m_blame.isEmpty() ? 0 : m_blameW;
}

void DiffCanvas::publishLayout()
{
    updateScroll();
    placeMdViews();
    viewport()->update();
    emitVisibleFile();
    emit layoutChanged();
}

int DiffCanvas::fileBands(int fileIndex, int *end) const
{
    int start = 0;
    while (start < m_bands.size() && m_bands.at(start).file != fileIndex)
        ++start;
    int cursor = start;
    while (cursor < m_bands.size() && m_bands.at(cursor).file == fileIndex)
        ++cursor;
    *end = cursor;
    return start;
}

void DiffCanvas::appendTail(const QList<Band> &tail, int delta)
{
    for (const Band &band : tail) {
        Band shifted = band;
        shifted.y += delta;
        m_bands.append(shifted);
    }
    m_docH += delta;
}

void DiffCanvas::relayoutFile(int fileIndex)
{
    if (layoutStale()) {
        rebuild();
        return;
    }
    int end = 0;
    const int start = fileBands(fileIndex, &end);
    if (start >= m_bands.size())
        return;
    const int top = m_bands.at(start).y;
    const int nextY = end < m_bands.size() ? m_bands.at(end).y : m_docH - 12;
    const QList<Band> tail = m_bands.mid(end);
    m_bands.resize(start);
    int y = top;
    addFileBands(fileIndex, &y);
    appendTail(tail, y - nextY);
    keepScroll(top, y - nextY);
}

namespace {

quint64 rowKey(const DiffRow &row)
{
    if (row.leftNum > 0)
        return quint64(quint32(row.leftNum));
    return (quint64(1) << 32) | quint32(row.rightNum);
}

void shiftFile(int *index, int dropped)
{
    if (*index == dropped)
        *index = -1;
    else if (*index > dropped)
        --*index;
}

} // namespace

void DiffCanvas::shiftDropped(int file)
{
    shiftFile(&m_selFile, file);
    if (m_selFile < 0)
        m_selRow = -1;
    if (m_hoverFile == file) {
        m_hoverFile = -1;
        m_hoverRow = -1;
    } else {
        shiftFile(&m_hoverFile, file);
    }
    shiftFile(&m_checkFile, file);
    shiftFile(&m_lastFile, file);
}

void DiffCanvas::keepFileOpen(int file, const FileDiff &next)
{
    QSet<quint64> lines;
    const QList<DiffRow> &prior = m_doc.files.at(file).rows;
    for (int row : m_open.at(file)) {
        if (row >= 0 && row < prior.size())
            lines.insert(rowKey(prior.at(row)));
    }
    m_open[file].clear();
    for (int row = 0; row < next.rows.size(); ++row) {
        if (lines.contains(rowKey(next.rows.at(row))))
            m_open[file].insert(row);
    }
}

void DiffCanvas::takeLife(const DiffDoc &doc)
{
    copyLife(&m_doc, doc);
    viewport()->update();
}

void DiffCanvas::setFile(int file, const FileDiff &next)
{
    if (file < 0 || file >= m_doc.files.size())
        return;
    hidePicZoom();
    keepFileOpen(file, next);
    m_doc.files[file] = next;
    measureGutters();
    m_wrapW[file] = -1;
    clearMark();
    relayoutFile(file);
    publishLayout();
}

void DiffCanvas::dropFile(int file)
{
    if (file < 0 || file >= m_doc.files.size())
        return;
    hidePicZoom();
    m_doc.files.removeAt(file);
    m_open.removeAt(file);
    m_wrapW.removeAt(file);
    m_gutterOf.removeAt(file);
    m_laid.removeAt(file);
    shiftDropped(file);
    clearMark();
    rebuild();
    publishLayout();
}
