// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "LangTune.hpp"

#include <QCursor>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QScrollBar>
#include <QUrl>

bool DiffCanvas::jumpMod(Qt::KeyboardModifiers mods) const
{
    // Command on macOS and Control on Linux both arrive as ControlModifier.
    return mods.testFlag(Qt::ControlModifier);
}

bool DiffCanvas::canFollow(int x, int y) const
{
    if (!m_link.isEmpty() || i18nJump(textAt(x, y)).found())
        return true;
    return defFollows();
}

// Whether the held definition spot, when it resolves, gives the hand cursor and a jump.
bool DiffCanvas::defFollows() const
{
    const QString name = langSeek(m_defSpot.root, m_defSpot.path, m_defSpot.line, m_defSpot.name, m_defSpot.old);
    if (name.isEmpty() || m_root.isEmpty())
        return false;
    if (lookupDef(m_defSpot).found() || lookupUse(m_defSpot).found())
        return true;
    if (!langReadyFor(m_root, name, m_defSpot.old) || langBusy())
        return false;
    return !moreUse(m_defSpot).isEmpty();
}

void DiffCanvas::followHand()
{
    const QPoint local = viewport()->mapFromGlobal(QCursor::pos());
    if (jumpMod(QGuiApplication::queryKeyboardModifiers()) && viewport()->rect().contains(local)) {
        const int y = local.y() + verticalScrollBar()->value();
        if (canFollow(local.x(), y))
            viewport()->setCursor(Qt::PointingHandCursor);
    }
}

void DiffCanvas::placeCursor()
{
    if (m_dragText || m_sizing)
        return;
    const QPoint local = viewport()->mapFromGlobal(QCursor::pos());
    if (!viewport()->rect().contains(local))
        return;
    const int y = local.y() + verticalScrollBar()->value();
    hoverCursor(paneBand(local.x(), y), local.x());
    followHand();
}

void DiffCanvas::holdJump(const LangSpot &spot)
{
    m_jumpSpot = spot;
}

bool DiffCanvas::deferJump(const LangSpot &spot)
{
    const QString sought = langSeek(spot.root, spot.path, spot.line, spot.name, spot.old);
    if (sought.isEmpty() || langReadyFor(m_root, sought, spot.old) || lookupDef(spot).found()
        || lookupUse(spot).found())
        return false;
    holdJump(spot);
    seek(sought);
    return true;
}

bool DiffCanvas::openShown(const LangSpot &spot) const
{
    return m_defHit.found() && spot.path == m_defSpot.path && spot.line == m_defSpot.line && spot.name == m_defSpot.name
        && spot.old == m_defSpot.old;
}

LangSpot DiffCanvas::clickSpot(const TextMark &hit) const
{
    int line = 0;
    QString receiver;
    bool onDef = false;
    const QString name =
        hit.code ? methodName(hit.file, hit.row, hit.old, hit.pos, &line, &receiver, &onDef) : QString();
    if (name.isEmpty() || line <= 0 || m_root.isEmpty())
        return {};
    return defSpot(m_root, sidePath(m_doc.files.at(hit.file), hit.old), line, hit.pos, name, receiver, onDef, hit.old);
}

void DiffCanvas::chooseDef(int x, int y)
{
    const TextMark hit = textAt(x, y);
    const LangSpot spot = clickSpot(hit);
    const LangDef shown = openShown(spot) ? m_defHit : LangDef();
    stopDef();
    if (openMark(hit))
        return;
    if (shown.found()) {
        emit openDefinition(shown.path, shown.line, shown.prior || shown.old);
        return;
    }
    if (spot.name.isEmpty() || deferJump(spot))
        return;
    openSpot(spot);
}

bool DiffCanvas::openSpot(const LangSpot &spot)
{
    LangDef def = lookupDef(spot);
    if (!def.found()) {
        if (const QString more = moreUse(spot); !more.isEmpty()) {
            holdJump(spot);
            seek(more);
            return true;
        }
        def = lookupUse(spot);
    }
    if (def.found()) {
        emit openDefinition(def.path, def.line, def.prior || def.old);
        return false;
    }
    if (!langBusy())
        return false;
    holdJump(spot);
    return true;
}

// A mark that opens a repository file without going through the name lookup:
// a written link, or a translation key with a locale entry.
bool DiffCanvas::openMark(const TextMark &hit)
{
    if (const QString link = linkPath(hit); !link.isEmpty()) {
        if (const QUrl url(link); !url.scheme().isEmpty()) {
            QDesktopServices::openUrl(url);
            return true;
        }
        emit openDefinition(link, 1, false);
        return true;
    }
    return openI18n(hit);
}

void DiffCanvas::finishJump()
{
    if (m_jumpSpot.name.isEmpty())
        return;
    if (!openSpot(m_jumpSpot))
        m_jumpSpot = {};
}
