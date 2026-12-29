// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "BlamePopup.hpp"

#include <QCursor>

void DiffCanvas::armBlameTip()
{
    m_blameTimer.setSingleShot(true);
    m_blameTimer.setInterval(280);
    connect(&m_blameTimer, &QTimer::timeout, this, &DiffCanvas::showBlameTip);
    m_blameHide.setSingleShot(true);
    m_blameHide.setInterval(500);
    connect(&m_blameHide, &QTimer::timeout, this, &DiffCanvas::hideBlameTip);
}

bool DiffCanvas::overBlameTip() const
{
    return m_blamePopup && m_blamePopup->isVisible()
        && m_blamePopup->rect().contains(m_blamePopup->mapFromGlobal(QCursor::pos()));
}

void DiffCanvas::keepBlameTip(const BlameLine &line)
{
    m_blameHide.stop();
    const bool open = m_blamePopup && m_blamePopup->isVisible();
    if (m_blameLine.hash == line.hash && (open || m_blameTimer.isActive()))
        return;
    m_blameLine = line;
    if (open)
        showBlameTip();
    else
        m_blameTimer.start();
}

BlamePopup *DiffCanvas::ensureBlamePopup()
{
    if (m_blamePopup)
        return static_cast<BlamePopup *>(m_blamePopup);
    auto *popup = new BlamePopup(this);
    popup->onEnter = [this] { m_blameHide.stop(); };
    popup->onLeave = [this] {
        if (!rect().contains(mapFromGlobal(QCursor::pos())))
            stopBlameTip();
        else
            dropBlameTip();
    };
    m_blamePopup = popup;
    return popup;
}

void DiffCanvas::showBlameTip()
{
    if (overBlameTip() || m_blameLine.hash.isEmpty())
        return;
    ensureBlamePopup()->present(m_blameLine, QCursor::pos());
}

void DiffCanvas::hideBlameTip()
{
    if (overBlameTip())
        return;
    m_blameLine = {};
    if (m_blamePopup)
        m_blamePopup->hide();
}

void DiffCanvas::dropBlameTip()
{
    m_blameTimer.stop();
    if (overBlameTip())
        return;
    if (m_blamePopup && m_blamePopup->isVisible()) {
        m_blameHide.start();
        return;
    }
    m_blameHide.stop();
    m_blameLine = {};
}

void DiffCanvas::stopBlameTip()
{
    m_blameTimer.stop();
    m_blameHide.stop();
    m_blameLine = {};
    if (m_blamePopup)
        m_blamePopup->hide();
}

void DiffCanvas::dropTips()
{
    dropDef();
    dropBlameTip();
}
