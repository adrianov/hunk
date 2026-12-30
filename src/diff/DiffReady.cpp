// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffPopup.hpp"
#include "LangTune.hpp"

#include <QCursor>
#include <QScrollBar>

namespace {

LangDef defOrUse(const LangSpot &spot)
{
    const LangDef def = lookupDef(spot);
    return def.found() ? def : lookupUse(spot);
}

} // namespace

bool DiffCanvas::hoverSpot(int x, int y, LangSpot *spot) const
{
    const TextMark hit = textAt(x, y);
    int line = 0;
    QString receiver;
    bool onDef = false;
    const QString name =
        hit.code ? methodName(hit.file, hit.row, hit.old, hit.pos, &line, &receiver, &onDef) : QString();
    if (name.isEmpty() || line <= 0 || m_root.isEmpty())
        return false;
    *spot = defSpot(m_root, sidePath(m_doc.files.at(hit.file), hit.old), line, hit.pos, name, receiver, onDef, hit.old);
    return true;
}

void DiffCanvas::hoverDef(int x, int y)
{
    m_link = linkPath(textAt(x, y));
    LangSpot spot;
    if (!hoverSpot(x, y, &spot)) {
        dropDef();
        return;
    }
    keepDef(spot);
}

void DiffCanvas::refreshDef()
{
    const QPoint local = viewport()->mapFromGlobal(QCursor::pos());
    if (!viewport()->rect().contains(local))
        return;
    LangSpot spot;
    if (!hoverSpot(local.x(), local.y() + verticalScrollBar()->value(), &spot))
        return;
    if (!openShown(spot))
        m_defHit = {};
    m_defSpot = spot;
}

void DiffCanvas::indexReady()
{
    if (m_defWait && !m_defTimer.isActive())
        showDef();
    finishJump();
    followHand();
}

void DiffCanvas::presentDef(const LangDef &def)
{
    m_defWait = false;
    if (def.found()) {
        m_defHit = def;
        ensurePopup()->present(def, m_mono, QCursor::pos(), m_defSpot.path);
        followHand();
        return;
    }
    m_defHit = {};
    if (m_defPopup)
        m_defPopup->hide();
}

void DiffCanvas::showDef()
{
    if (overDef())
        return;
    if (m_defSpot.name.isEmpty() || m_root.isEmpty()) {
        m_defWait = false;
        return;
    }
    refreshDef();
    if (awaitSeek())
        return;
    const LangDef def = defOrUse(m_defSpot);
    if (langBusy() && !def.found()) {
        m_defWait = true;
        return;
    }
    presentDef(def);
}
