// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "MdRead.hpp"
#include "MdView.hpp"

#include <QLabel>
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
    // Kept 1x1 and hidden until the first show, where attachMdViews does the real work.
    m_mdLeft = new MdView(viewport());
    m_mdRight = new MdView(viewport());
    m_mdLeft->resize(1, 1);
    m_mdLeft->hide();
    m_mdRight->resize(1, 1);
    m_mdRight->hide();
    // Covers the live views while their pages still present nothing; see coverMd.
    m_mdCurtain = new QLabel(viewport());
    m_mdCurtain->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_mdCurtain->hide();
    connect(m_mdLeft, &MdView::revealed, this, [this] { mdRevealed(); });
    connect(m_mdRight, &MdView::revealed, this, [this] { mdRevealed(); });
    // A placement that lands inside a wheel burst only arms the reveal; showing and
    // hiding the views every few ticks flips their render surfaces and stresses the
    // GL context clean-up path. This re-places once the input goes quiet.
    m_mdSettle.setSingleShot(true);
    m_mdSettle.setInterval(300);
    connect(&m_mdSettle, &QTimer::timeout, this, &DiffCanvas::placeMdViews);
}

// A web view attaching to an on-screen window flips its surface type and recreates the
// window, blanking it for a frame. Show and hide both here, while the first show is still
// being processed and the window has painted nothing yet, so the recreate lands inside the
// launch and a later Rendered switch is quiet. A blank page also warms the renderer for it.
void DiffCanvas::attachMdViews()
{
    if (m_mdAttached)
        return;
    m_mdAttached = true;
    for (MdView *view : {m_mdLeft, m_mdRight}) {
        view->show();
        view->hide();
        view->setHtml(QStringLiteral("<html><body></body></html>"));
    }
}

void DiffCanvas::hideMdViews()
{
    if (m_mdLeft)
        m_mdLeft->hide();
    if (m_mdRight)
        m_mdRight->hide();
    if (m_mdCurtain)
        m_mdCurtain->hide();
    m_mdReveal = 0;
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
    // The view stays visible from here on so the compositor keeps producing
    // frames; coverMd holds the snapshot slice above it until the presented
    // frame settles on the scrolled content, so neither the page's blank
    // background nor a stale slice reaches the screen. Inside a wheel burst the
    // canvas hides the views anyway, so only arm here and let the settle timer
    // place them once the input goes quiet.
    view->revealOnScroll(true);
    view->scrollPage(pageY);
    if (m_mdScroll.isValid() && m_mdScroll.elapsed() < 400)
        m_mdSettle.start();
    else {
        view->show();
        view->raise();
    }
}

// Holds the exact pixels the canvas painted before the live views appeared, so
// the swap from snapshot to live page lands on a frame that already carries
// content instead of the page's blank background.
void DiffCanvas::coverMd(const QRect &box, const QPixmap &under, int pending)
{
    if (!m_mdCurtain)
        return;
    m_mdReveal = pending;
    m_mdCurtain->setGeometry(box);
    m_mdCurtain->setPixmap(under);
    m_mdCurtain->show();
    m_mdCurtain->raise();
}

void DiffCanvas::mdRevealed()
{
    if (m_mdReveal > 0 && --m_mdReveal == 0 && m_mdCurtain)
        m_mdCurtain->hide();
}

// Unless this placement is a transient re-place during a live scroll, cover the band
// with the canvas's own pixels: the live views the curtain covers are shown by now, so
// a widget grab would composite them, and a repaint of the covered rect never paints.
void DiffCanvas::curtainMd(const QRect &band, int pending)
{
    if (m_mdScroll.isValid() && m_mdScroll.elapsed() < 400)
        return;
    coverMd(band, mdBitsSlice(band), pending);
}

void DiffCanvas::showOneMd(const FileDiff &file, const ReadText &text, const QString &key, int clipTop, int high, int viewW,
                           int pageY)
{
    const QRect band(0, clipTop, viewW, high);
    placeMdSide(m_mdLeft, band, key + QLatin1String("/one"), file.removed ? text.left : text.right, text.dir, pageY);
    m_mdRight->revealOnScroll(false);
    m_mdRight->hide();
    curtainMd(band, 1);
}

void DiffCanvas::showPairMd(const ReadText &text, const QString &key, int clipTop, int high, int split, int viewW, int pageY)
{
    const QRect band(0, clipTop, viewW, high);
    placeMdSide(m_mdLeft, QRect(0, clipTop, split, high), key + QLatin1String("/left"), text.left, text.dir, pageY);
    placeMdSide(m_mdRight, QRect(split, clipTop, viewW - split, high), key + QLatin1String("/right"), text.right, text.dir,
                pageY);
    curtainMd(band, 2);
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
