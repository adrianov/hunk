// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffPopup.hpp"
#include "LangTune.hpp"

#include <QCursor>
#include <QPointer>
#include <QThreadPool>

namespace {

LangDef defOrUse(const LangSpot &spot)
{
    const LangDef def = lookupDef(spot);
    return def.found() ? def : lookupUse(spot);
}

QString seekName(const LangSpot &spot)
{
    return langSeek(spot.root, spot.path, spot.line, spot.name);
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
}

void DiffCanvas::onScroll()
{
    // Qt blits the scrolled backing store and repaints only the exposed strip; the strip
    // alone would keep stale pixels wherever a full render was pending, so ask for the whole view.
    viewport()->update();
    emitVisibleFile();
    stopDef();
}

bool DiffCanvas::seekBusy(const QString &name) const
{
    return name.isEmpty() || m_root.isEmpty() || m_seeking.contains(name)
        || langReadyFor(m_root, name, m_defSpot.old || m_jumpSpot.old);
}

void DiffCanvas::afterSeek(const QString &name)
{
    m_seeking.remove(name);
    if (m_defWait && seekName(m_defSpot) == name && !m_defTimer.isActive())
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
    return true;
}

void DiffCanvas::setRoot(const QString &root)
{
    if (root == m_root)
        return;
    m_root = root;
    m_seeking.clear();
    clearAllBlame();
    stopDef();
    if (root.isEmpty())
        return;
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
    if (m_defPopup)
        m_defPopup->hide();
    m_defTimer.start();
}

void DiffCanvas::hoverDef(int x, int y)
{
    const TextMark hit = textAt(x, y);
    m_link = linkPath(hit);
    int line = 0;
    QString receiver;
    bool onDef = false;
    const QString name =
        hit.code ? methodName(hit.file, hit.row, hit.old, hit.pos, &line, &receiver, &onDef) : QString();
    if (name.isEmpty() || line <= 0 || m_root.isEmpty()) {
        dropDef();
        return;
    }
    keepDef(defSpot(m_root, sidePath(m_doc.files.at(hit.file), hit.old), line, hit.pos, name, receiver, onDef, hit.old));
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

void DiffCanvas::showDef()
{
    if (overDef())
        return;
    if (m_defSpot.name.isEmpty() || m_root.isEmpty()) {
        m_defWait = false;
        return;
    }
    if (awaitSeek())
        return;
    const LangDef def = defOrUse(m_defSpot);
    m_defWait = false;
    if (def.found()) {
        ensurePopup()->present(def, m_mono, QCursor::pos(), m_defSpot.path);
        followHand();
        return;
    }
    if (m_defPopup)
        m_defPopup->hide();
}
