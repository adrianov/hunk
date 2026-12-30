// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include "MdHtml.hpp"

#include <QVariant>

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
        // The page sits at m_pending now; revealing only here keeps the first
        // frame from flashing the slice at the previous offset.
        if (y == m_pending && m_revealOnScroll) {
            m_revealOnScroll = false;
            show();
            raise();
        }
        flushScroll();
    });
}

void MdView::revealOnScroll(bool on)
{
    m_revealOnScroll = on;
}

void MdView::showSide(const QString &next, const MdSide &side, const QString &dir, bool dark)
{
    if (key == next)
        return;
    key = next;
    showMarkdown(this, side, dir, dark);
}

void MdView::scrollPage(int y)
{
    m_pending = qMax(0, y);
    flushScroll();
}
