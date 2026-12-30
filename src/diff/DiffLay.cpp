// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include <QCoreApplication>
#include <QScrollBar>

void DiffCanvas::holdPaint(bool on)
{
    if (on) {
        if (m_paintHold++ == 0)
            viewport()->setUpdatesEnabled(false);
        return;
    }
    if (m_paintHold > 0 && --m_paintHold == 0)
        viewport()->setUpdatesEnabled(true);
}

void DiffCanvas::keepUi()
{
    if (!m_uiClock.isValid()) {
        m_uiClock.start();
        return;
    }
    if (m_uiClock.elapsed() < 40)
        return;
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    m_uiClock.restart();
}

void DiffCanvas::colorDoc()
{
    dropMarkdown();
}

bool DiffCanvas::takeWait()
{
    if (!m_docWait)
        return false;
    m_docWait = false;
    setDoc(m_waitDoc, m_waitSkip, m_waitAnchor, m_waitOffset);
    return true;
}

void DiffCanvas::applyDoc(const DiffDoc &doc, const QSet<int> &skip)
{
    m_wrapTimer.stop();
    m_message.clear();
    m_doc = doc;
    m_skip = skip;
    m_open = QVector<QSet<int>>(m_doc.files.size());
    m_wrapW = QVector<int>(m_doc.files.size(), -1);
    m_laid = QVector<char>(m_doc.files.size(), 0);
    m_viewW = -1;
    colorDoc();
    m_selFile = m_selRow = m_hoverFile = m_hoverRow = m_checkFile = m_lastFile = -1;
    clearMark();
    stopDef();
    hidePicZoom();
}

bool DiffCanvas::fileLaid(int file) const
{
    return file >= 0 && file < m_laid.size() && m_laid.at(file);
}

void DiffCanvas::addNoteBand(int fileIndex, int high, int *y)
{
    m_bands.push_back(Band{Band::Note, fileIndex, -1, *y, high});
    *y += high;
}

namespace {

bool noteOnly(const FileDiff &file)
{
    return !file.pending && (imageFile(file) || (!file.packed && (file.binary || file.rows.isEmpty())));
}

} // namespace

void DiffCanvas::holdFile(int fileIndex, int *y)
{
    const int high = holdHigh(m_doc.files.at(fileIndex));
    m_bands.push_back(Band{Band::Hold, fileIndex, -1, *y, high});
    *y += high;
}

void DiffCanvas::layFileRows(int fileIndex, int *y)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    if (!file.rows.isEmpty())
        addRowBands(fileIndex, y);
    if (file.packed)
        addNoteBand(fileIndex, noteHigh(fileIndex), y);
}

void DiffCanvas::addFileBody(int fileIndex, int *y)
{
    if (renderedFile(fileIndex)) {
        addNoteBand(fileIndex, renderedHigh(fileIndex), y);
        return;
    }
    if (noteOnly(m_doc.files.at(fileIndex))) {
        addNoteBand(fileIndex, noteHigh(fileIndex), y);
        return;
    }
    if (!fileLaid(fileIndex))
        holdFile(fileIndex, y);
    else
        layFileRows(fileIndex, y);
}

void DiffCanvas::addFileBands(int fileIndex, int *y)
{
    m_bands.push_back(Band{Band::Header, fileIndex, -1, *y, m_headerH});
    *y += m_headerH;
    addFileBody(fileIndex, y);
    *y += 16;
}

void DiffCanvas::layBands()
{
    m_wrapTimer.stop();
    ensureFont();
    prepareWidth();
    m_bands.clear();
    int y = 0;
    for (int fileIndex : listedOrder(m_doc)) {
        if (!m_skip.contains(fileIndex))
            addFileBands(fileIndex, &y);
        keepUi();
    }
    m_docH = y + 12;
    layShown();
}

int DiffCanvas::holdHigh(const FileDiff &file) const
{
    const int rows = qMax(1, file.pending ? file.guessRows : file.rows.size()) * m_rowH;
    return file.packed ? rows + m_rowH : rows;
}

void DiffCanvas::ensureFile(int file)
{
    if (file < 0 || file >= m_laid.size() || file >= m_doc.files.size())
        return;
    const bool unread = m_doc.files.at(file).pending;
    loadPending(&m_doc.files[file], m_root);
    // Full Project files arrive unread, so size the gutter from the lines that just loaded.
    if (unread && !m_doc.files.at(file).pending)
        measureGutters();
    if (fileLaid(file))
        return;
    m_laid[file] = 1;
    relayoutFile(file);
}

bool DiffCanvas::bandNear(const Band &band, int top, int bottom) const
{
    return band.y <= bottom && band.y + band.h >= top;
}

void DiffCanvas::layShown()
{
    const int scrollY = verticalScrollBar()->value();
    const int viewH = qMax(1, viewport()->height());
    const int top = qMax(0, scrollY - viewH);
    const int bottom = scrollY + viewH * 2;
    QList<int> need;
    for (const Band &band : m_bands) {
        if (band.kind == Band::Hold && bandNear(band, top, bottom))
            need.append(band.file);
    }
    for (int file : need)
        ensureFile(file);
    if (!need.isEmpty())
        updateScroll();
}
