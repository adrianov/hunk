// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include <QMouseEvent>
#include <QScrollBar>

namespace {

constexpr int kBlameGrab = 5;

} // namespace

bool DiffCanvas::blameBand(const Band *band) const
{
    if (!band || band->file < 0 || band->file >= m_doc.files.size())
        return false;
    return band->kind == Band::Row || band->kind == Band::Note || band->kind == Band::Pad;
}

int DiffCanvas::blameBase(const Band *band, int x) const
{
    bool left = false;
    return sideOrigin(m_doc.files.at(band->file).singlePane(), x, &left) + gutterAt(band->file);
}

bool DiffCanvas::onBlameEdge(const Band *band, int x) const
{
    if (!blameBand(band))
        return false;
    const FileDiff &file = m_doc.files.at(band->file);
    if (blameWidth(file.path()) <= 0)
        return false;
    return qAbs(x - blameBase(band, x) - m_blameW) <= kBlameGrab;
}

bool DiffCanvas::onEdge(const Band *band, int x) const
{
    return onSplit(band, x) || onBlameEdge(band, x);
}

bool DiffCanvas::grabBlame(const Band *band, int x)
{
    if (!onBlameEdge(band, x))
        return false;
    m_blameBase = blameBase(band, x);
    m_blameDx = m_blameBase + m_blameW - x;
    m_dragBlame = true;
    m_sizing = true;
    m_hoverFile = m_hoverRow = -1;
    stopBlameTip();
    viewport()->grabMouse();
    viewport()->setCursor(Qt::SplitHCursor);
    viewport()->update();
    return true;
}

bool DiffCanvas::grabEdge(const Band *band, int x)
{
    return grabSplit(band, x) || grabBlame(band, x);
}

bool DiffCanvas::dragBlame(int x, QMouseEvent *mouse)
{
    if (!m_dragBlame)
        return false;
    if (mouse->buttons().testFlag(Qt::LeftButton))
        moveBlame(x);
    return true;
}

bool DiffCanvas::dragEdge(int x, QMouseEvent *mouse)
{
    return dragSplit(x, mouse) || dragBlame(x, mouse);
}

void DiffCanvas::moveBlame(int x)
{
    const int next = clampBlame(x + m_blameDx - m_blameBase);
    if (next == m_blameW && m_blameUser == next)
        return;
    m_blameUser = next;
    m_blameW = next;
    viewport()->update();
    if (!m_wrapTimer.isActive())
        m_wrapTimer.start();
}

void DiffCanvas::commitBlame()
{
    m_wrapTimer.stop();
    if (!m_doc.files.isEmpty() && layoutStale())
        rebuild();
}

bool DiffCanvas::releaseBlame(QMouseEvent *mouse)
{
    if (!m_dragBlame || mouse->button() != Qt::LeftButton)
        return false;
    m_dragBlame = false;
    m_sizing = false;
    viewport()->releaseMouse();
    commitBlame();
    emit blameWidthChanged(m_blameUser);
    hoverMouse(mouse);
    return true;
}

bool DiffCanvas::releaseEdge(QMouseEvent *mouse)
{
    return releaseSplit(mouse) || releaseBlame(mouse);
}

bool DiffCanvas::evenBlame(QMouseEvent *mouse)
{
    const int y = int(mouse->position().y()) + verticalScrollBar()->value();
    const int x = int(mouse->position().x());
    if (!onBlameEdge(paneBand(x, y), x))
        return false;
    if (m_blameUser == 0)
        return true;
    m_blameUser = 0;
    measureBlame();
    commitBlame();
    emit blameWidthChanged(0);
    hoverMouse(mouse);
    return true;
}
