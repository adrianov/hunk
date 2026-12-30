// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffPopup.hpp"
#include "LangTune.hpp"

#include <QCursor>
#include <QPointer>
#include <QThreadPool>

namespace {

QString seekName(const LangSpot &spot)
{
    return langSeek(spot.root, spot.path, spot.line, spot.name, spot.old);
}

bool sameHover(const LangSpot &left, const LangSpot &right)
{
    return left.name == right.name && left.path == right.path && left.line == right.line
        && left.receiver == right.receiver && left.onDef == right.onDef && left.old == right.old;
}

} // namespace

void DiffCanvas::armHover()
{
    keepBars();
    m_defTimer.setSingleShot(true);
    m_defTimer.setInterval(280);
    connect(&m_defTimer, &QTimer::timeout, this, &DiffCanvas::showDef);
    m_defHide.setSingleShot(true);
    m_defHide.setInterval(500);
    connect(&m_defHide, &QTimer::timeout, this, &DiffCanvas::hideDef);
    m_mdIdle.setSingleShot(true);
    m_mdIdle.setInterval(180);
    connect(&m_mdIdle, &QTimer::timeout, this, [this] {
        m_mdScrolling = false;
        placeMdViews();
    });
    armBlameTip();
}

void DiffCanvas::onScroll()
{
    // Qt blits the scrolled backing store and repaints only the exposed strip; the strip
    // alone would keep stale pixels wherever a full render was pending, so ask for the whole view.
    viewport()->update();
    emitVisibleFile();
    stopDef();
    // While the wheel is running the canvas blits instantly but the live page scroll is
    // async (renderer IPC + raster), so the overlay would lag and tear. Hide it during
    // the run and bring it back, synced, once scrolling pauses. The flag keeps relayouts
    // that land mid-run from revealing what this handler just hid.
    m_mdScrolling = true;
    hideMdViews();
    m_mdIdle.start();
}

bool DiffCanvas::seekBusy(const QString &name) const
{
    return name.isEmpty() || m_root.isEmpty() || m_seeking.contains(name)
        || langReadyFor(m_root, name, m_defSpot.old || m_jumpSpot.old);
}

void DiffCanvas::afterSeek(const QString &name)
{
    m_seeking.remove(name);
    if (seekName(m_defSpot) == name && !m_defTimer.isActive())
        showDef();
    finishJump();
}

void DiffCanvas::seek(const QString &name)
{
    if (seekBusy(name))
        return;
    m_seeking.insert(name);
    const QString root = m_root;
    const bool fromOld = m_defSpot.old || m_jumpSpot.old;
    QPointer<DiffCanvas> alive(this);
    QThreadPool::globalInstance()->start([alive, root, name, fromOld] {
        langEnsure(root, name);
        if (fromOld)
            langEnsureOld(root, name);
        if (alive)
            QMetaObject::invokeMethod(alive.data(), [alive, name] { if (alive) alive->afterSeek(name); }, Qt::QueuedConnection);
    });
}

bool DiffCanvas::awaitSeek()
{
    const QString name = seekName(m_defSpot);
    if (name.isEmpty() || langReadyFor(m_root, name, m_defSpot.old))
        return false;
    m_defWait = true;
    seek(name);
    return !lookupDef(m_defSpot).found() && !lookupUse(m_defSpot).found();
}

void DiffCanvas::setRoot(const QString &root)
{
    if (root == m_root)
        return;
    m_root = root;
    m_seeking.clear();
    dropMarkdown();
    clearAllBlame();
    stopDef();
    if (root.isEmpty())
        return;
    langAsync(this);
    QPointer<DiffCanvas> alive(this);
    warmLang(root, this, [alive] {
        if (!alive)
            return;
        if (alive->m_defWait && !alive->m_defTimer.isActive())
            alive->showDef();
        alive->finishJump();
    });
}

bool DiffCanvas::overDef() const
{
    return m_defPopup && m_defPopup->isVisible() && m_defPopup->rect().contains(m_defPopup->mapFromGlobal(QCursor::pos()));
}

void DiffCanvas::clearDef()
{
    m_defSpot = {};
    m_defHit = {};
    m_defWait = false;
}

void DiffCanvas::dropDef()
{
    m_defTimer.stop();
    m_defWait = false;
    if (overDef())
        return;
    if (m_defPopup && m_defPopup->isVisible()) {
        m_defHide.start();
        return;
    }
    m_defHide.stop();
    clearDef();
}

void DiffCanvas::hideDef()
{
    if (overDef())
        return;
    clearDef();
    if (m_defPopup)
        m_defPopup->hide();
}

void DiffCanvas::stopDef()
{
    stopBlameTip();
    m_defTimer.stop();
    m_defHide.stop();
    clearDef();
    m_link.clear();
    m_jumpSpot = {};
    if (m_defPopup)
        m_defPopup->hide();
}

void DiffCanvas::keepDef(const LangSpot &spot)
{
    if (sameHover(spot, m_defSpot)) {
        m_defHide.stop();
        return;
    }
    m_defHide.stop();
    m_defSpot = spot;
    m_defHit = {};
    if (m_defPopup)
        m_defPopup->hide();
    m_defTimer.start();
}

DefPopup *DiffCanvas::ensurePopup()
{
    if (m_defPopup)
        return static_cast<DefPopup *>(m_defPopup);
    auto *popup = new DefPopup(this);
    popup->onEnter = [this] { m_defHide.stop(); };
    popup->onLeave = [this] {
        if (!rect().contains(mapFromGlobal(QCursor::pos())))
            stopDef();
        else
            dropDef();
    };
    m_defPopup = popup;
    return popup;
}
