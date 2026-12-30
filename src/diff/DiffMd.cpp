// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "MdRead.hpp"
#include "MdView.hpp"

#include <QScrollBar>
#include <QWheelEvent>

namespace {

bool mdChild(const QWidget *widget, const QWidget *view)
{
    for (const QWidget *at = widget; at; at = at->parentWidget()) {
        if (at == view)
            return true;
    }
    return false;
}

struct MdBox {
    int clipTop = 0;
    int clipBot = 0;
    int pageY = 0;
    int viewW = 0;
    int split = 0;
    bool one = false;
};

MdBox mdBox(int bandY, int bandH, bool onePane, int scroll, int headerH, int viewH, int viewW, int split)
{
    MdBox box;
    const int viewTop = bandY - scroll;
    box.clipTop = qMax(viewTop, headerH);
    box.clipBot = qMin(viewTop + bandH, viewH);
    box.pageY = box.clipTop - viewTop;
    box.viewW = viewW;
    box.one = onePane;
    box.split = onePane ? viewW : split;
    return box;
}

} // namespace

void DiffCanvas::armMdViews()
{
    m_mdLeft = new MdView(viewport());
    m_mdRight = new MdView(viewport());
    // A web view attaching to an on-screen window recreates it and flashes.
    // Attach both while the window is still hidden, so a later Rendered switch is quiet.
    m_mdLeft->resize(1, 1);
    m_mdLeft->show();
    m_mdLeft->hide();
    m_mdRight->resize(1, 1);
    m_mdRight->show();
    m_mdRight->hide();
}

void DiffCanvas::hideMdViews()
{
    if (m_mdLeft)
        m_mdLeft->hide();
    if (m_mdRight)
        m_mdRight->hide();
}

const DiffCanvas::Band *DiffCanvas::liveMd() const
{
    const int scroll = verticalScrollBar()->value();
    const int top = scroll + headerHeight();
    const int bot = scroll + viewport()->height();
    for (const Band &band : m_bands) {
        if (band.kind != Band::Note || !renderedFile(band.file))
            continue;
        if (band.y + band.h > top && band.y < bot)
            return &band;
    }
    return nullptr;
}

void DiffCanvas::placeMdSide(MdView *view, const QRect &box, const QString &key, const MdSide &side, const QString &dir,
                             int pageY)
{
    if (box.height() <= 0 || box.width() <= 0) {
        view->revealOnScroll(false);
        view->hide();
        return;
    }
    view->setGeometry(box);
    view->showSide(key, side, dir, kBg.lightness() < 128);
    // Show only once the async scrollTo has landed: the canvas snapshot beneath
    // already sits at the right offset, so a reveal before that would flash a
    // stale slice for a frame.
    view->revealOnScroll(true);
    view->scrollPage(pageY);
}

void DiffCanvas::showOneMd(const FileDiff &file, const ReadText &text, const QString &key, int clipTop, int high, int viewW,
                           int pageY)
{
    placeMdSide(m_mdLeft, QRect(0, clipTop, viewW, high), key + QLatin1String("/one"),
                file.removed ? text.left : text.right, text.dir, pageY);
    m_mdRight->revealOnScroll(false);
    m_mdRight->hide();
}

void DiffCanvas::showPairMd(const ReadText &text, const QString &key, int clipTop, int high, int split, int viewW, int pageY)
{
    placeMdSide(m_mdLeft, QRect(0, clipTop, split, high), key + QLatin1String("/left"), text.left, text.dir, pageY);
    placeMdSide(m_mdRight, QRect(split, clipTop, viewW - split, high), key + QLatin1String("/right"), text.right, text.dir,
                pageY);
}

const DiffCanvas::Band *DiffCanvas::readyMd()
{
    const Band *band = liveMd();
    if (band && m_mdLeft && m_mdBy.contains(mdKey(band->file)))
        return band;
    hideMdViews();
    return nullptr;
}

void DiffCanvas::showLiveMd(const Band &band)
{
    const FileDiff &file = m_doc.files.at(band.file);
    const QString key = mdKey(band.file);
    if (!m_mdTextBy.contains(key))
        m_mdTextBy.insert(key, readFile(file, m_root));
    const ReadText text = m_mdTextBy.value(key);
    const int viewW = viewport()->width();
    const MdBox box = mdBox(band.y, band.h, file.singlePane() || file.removed, verticalScrollBar()->value(),
                            headerHeight(), viewport()->height(), viewW, pairSplit(viewW));
    const int high = box.clipBot - box.clipTop;
    if (box.one)
        showOneMd(file, text, key, box.clipTop, high, box.viewW, box.pageY);
    else
        showPairMd(text, key, box.clipTop, high, box.split, box.viewW, box.pageY);
}

void DiffCanvas::placeMdViews()
{
    if (m_mdScrolling)
        return;
    if (const Band *band = readyMd())
        showLiveMd(*band);
}

bool DiffCanvas::mdWheel(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Wheel || !m_mdLeft)
        return false;
    auto *widget = qobject_cast<QWidget *>(watched);
    if (!widget || (!mdChild(widget, m_mdLeft) && !mdChild(widget, m_mdRight)))
        return false;
    wheelEvent(static_cast<QWheelEvent *>(event));
    return true;
}
