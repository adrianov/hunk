// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "Syntax.hpp"

#include <QCoreApplication>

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
    for (FileDiff &file : m_doc.files) {
        highlightFile(&file);
        keepUi();
    }
}

bool DiffCanvas::takeWait()
{
    if (!m_docWait)
        return false;
    m_docWait = false;
    setDoc(m_waitDoc, m_waitLeft, m_waitRight, m_waitSkip, m_waitAnchor, m_waitOffset);
    return true;
}

void DiffCanvas::applyDoc(const DiffDoc &doc, const QString &leftLabel, const QString &rightLabel, const QSet<int> &skip)
{
    m_wrapTimer.stop();
    m_message.clear();
    m_doc = doc;
    m_skip = skip;
    m_open = QVector<QSet<int>>(m_doc.files.size());
    m_wrapW = QVector<int>(m_doc.files.size(), -1);
    m_viewW = -1;
    colorDoc();
    m_leftLabel = leftLabel;
    m_rightLabel = rightLabel;
    m_selFile = m_selRow = m_hoverFile = m_hoverRow = m_checkFile = m_lastFile = -1;
    clearMark();
    stopDef();
    hidePicZoom();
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
}
