// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include "MdHtml.hpp"

MdView::MdView(QWidget *parent)
    : QWebEngineView(parent)
{
    prepareMarkdown(this);
    // The page is still blank when the band first asks for an offset; keep it for the load.
    connect(this, &QWebEngineView::loadFinished, this, [this](bool) {
        if (m_pending > 0)
            page()->runJavaScript(QStringLiteral("window.scrollTo(0,%1)").arg(m_pending));
    });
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
    page()->runJavaScript(QStringLiteral("window.scrollTo(0,%1)").arg(m_pending));
}
