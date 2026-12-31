// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include "MdHtml.hpp"

#include <QTimer>
#include <QVariant>

namespace {

// A presented page frame shows glyphs or change marks; the background-only frame
// the compositor hands over first is uniform.
bool hasInk(const QImage &image)
{
    int lo = 255;
    int hi = 0;
    for (int y = 0; y < image.height(); y += 4) {
        for (int x = 0; x < image.width(); x += 4) {
            const QColor c = image.pixelColor(x, y);
            const int l = (c.red() + c.green() + c.blue()) / 3;
            lo = qMin(lo, l);
            hi = qMax(hi, l);
            if (hi - lo > 24)
                return true;
        }
    }
    return false;
}

} // namespace

MdView::MdView(QWidget *parent)
    : QWebEngineView(parent)
{
    prepareMarkdown(this);
    // The page is still blank when the band first asks for an offset; keep it for the load.
    connect(this, &QWebEngineView::loadFinished, this, [this](bool) {
        m_loaded = true;
        flushScroll();
    });
}

MdView::~MdView()
{
    // The page's pending JavaScript callbacks fire while it is destroyed and
    // would otherwise re-enter flushScroll and bind a fresh page on this view.
    m_revealOnScroll = false;
    m_dying = true;
}

// One scrollTo in flight: the page always runs the newest position queued while
// the last one ran, so fast wheel bursts never pile up and lag behind the feed.
void MdView::flushScroll()
{
    if (m_dying || m_scrollInFlight || !m_loaded)
        return;
    m_scrollInFlight = true;
    const int y = m_pending;
    page()->runJavaScript(QStringLiteral("window.scrollTo(0,%1)").arg(y), [this, y](const QVariant &) {
        m_scrollInFlight = false;
        // The page sits at m_pending now, but the compositor still has to swap
        // that frame in; hold the cover until the presented pixels agree.
        if (y == m_pending && m_revealOnScroll) {
            m_revealOnScroll = false;
            pollReveal(grab().toImage(), 0, 0);
        }
        // Only a newer position queued while this one ran needs another pass;
        // re-running with nothing queued would ping-pong runJavaScript forever
        // and starve the event loop.
        if (y != m_pending)
            flushScroll();
    });
}

// The view presents the page background, or the slice at the previous offset,
// until the compositor swaps in the frame for the new scroll position; showing
// it earlier reads as a flash over the canvas snapshot. Wait for the presented
// frame to carry the scrolled content: it changed since the scroll landed and
// shows ink, or it settled unchanged and inked across two polls, or the bound
// expired.
// A newer placement re-arms the reveal; polls from the older one must neither
// fire nor keep running, or they would drop the fresh cover too early.
void MdView::pollReveal(const QImage &before, int sameInk, int tries)
{
    if (m_dying)
        return;
    const int gen = m_revealGen;
    const QImage now = grab().toImage();
    const bool inked = hasInk(now);
    if ((inked && (now != before || sameInk >= 1)) || tries >= 40) {
        if (gen == m_revealGen)
            emit revealed();
        return;
    }
    const int same = now == before && inked ? sameInk + 1 : 0;
    QTimer::singleShot(40, this, [this, before, same, tries, gen] {
        if (gen != m_revealGen)
            return;
        pollReveal(before, same, tries + 1);
    });
}

void MdView::revealOnScroll(bool on)
{
    if (on && !m_revealOnScroll)
        ++m_revealGen;
    m_revealOnScroll = on;
}

void MdView::showSide(const QString &next, const MdSide &side, const QString &dir, bool dark)
{
    if (key == next)
        return;
    key = next;
    // setHtml swaps the page: the old page's scroll callback is dropped, which would
    // leave m_scrollInFlight wedged and block every later flush including the one from
    // loadFinished, so clear both states here and let the new load run the scroll.
    m_scrollInFlight = false;
    m_loaded = false;
    showMarkdown(this, side, dir, dark);
}

void MdView::scrollPage(int y)
{
    m_pending = qMax(0, y);
    flushScroll();
}
