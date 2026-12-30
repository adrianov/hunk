// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "MdRead.hpp"

#include <QMouseEvent>
#include <QScrollBar>

bool DiffCanvas::stickyZone(int viewY, int scrollY) const
{
    if (!headerStuck(scrollY))
        return false;
    const int top = stickyTop(scrollY);
    return viewY >= qMax(0, top) && viewY < top + m_headerH;
}

int DiffCanvas::stuckTitle(int scrollY, QRect *check) const
{
    const int file = fileAt(scrollY);
    if (file < 0)
        return -1;
    *check = titleCheck(QRect(0, stickyTop(scrollY), viewport()->width(), m_headerH));
    return file;
}

int DiffCanvas::bandTitle(int viewY, int scrollY, QRect *check) const
{
    const Band *band = bandAt(viewY + scrollY);
    if (!band || band->kind != Band::Header)
        return -1;
    *check = titleCheck(QRect(0, band->y - scrollY, viewport()->width(), band->h));
    return band->file;
}

int DiffCanvas::titleFile(int viewY, QRect *check) const
{
    const int scrollY = verticalScrollBar()->value();
    if (stickyZone(viewY, scrollY))
        return stuckTitle(scrollY, check);
    return bandTitle(viewY, scrollY, check);
}

QRect DiffCanvas::titleHeader(int viewY, const QRect &check) const
{
    const int scrollY = verticalScrollBar()->value();
    if (stickyZone(viewY, scrollY))
        return QRect(0, stickyTop(scrollY), viewport()->width(), m_headerH);
    return QRect(0, check.top() - (m_headerH - check.height()) / 2, viewport()->width(), m_headerH);
}

bool DiffCanvas::pressMode(int file, const QRect &header, int x, int viewY)
{
    if (!markdownFile(m_doc.files.at(file)))
        return false;
    const int mode = modeAt(header, x, viewY);
    if (mode < 0)
        return false;
    setRendered(m_doc.files.at(file).path(), mode == 1);
    return true;
}

bool DiffCanvas::titlePress(int x, int viewY)
{
    QRect check;
    const int file = titleFile(viewY, &check);
    if (file < 0)
        return false;
    if (pressMode(file, titleHeader(viewY, check), x, viewY))
        return true;
    if (!check.contains(x, viewY))
        return false;
    emit reviewRequested(file);
    return true;
}

bool DiffCanvas::hoverTitle(int x, int viewY)
{
    QRect check;
    const int file = titleFile(viewY, &check);
    const bool onCheck = file >= 0 && check.contains(x, viewY);
    const int hot = onCheck ? file : -1;
    if (hot != m_checkFile) {
        m_checkFile = hot;
        viewport()->update();
    }
    if (file < 0) {
        if (m_headTip) {
            m_headTip = false;
            setToolTip(QString());
        }
        return false;
    }
    m_headTip = true;
    m_hoverFile = m_hoverRow = -1;
    showTitleTip(file, onCheck, modeAt(titleHeader(viewY, check), x, viewY));
    return true;
}

void DiffCanvas::showTitleTip(int file, bool onCheck, int mode)
{
    const bool markdown = markdownFile(m_doc.files.at(file));
    const bool onMode = markdown && mode >= 0;
    QString tip = m_doc.files.at(file).lifeTip();
    if (onCheck)
        tip = m_doc.files.at(file).markTip();
    else if (onMode)
        tip = mode == 1 ? QStringLiteral("Show the rendered document") : QStringLiteral("Show the diff");
    setToolTip(tip);
    viewport()->setCursor(onCheck || onMode ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void DiffCanvas::takePress(QMouseEvent *mouse)
{
    const int x = int(mouse->position().x());
    const int viewY = int(mouse->position().y());
    stopBlameTip();
    if (titlePress(x, viewY))
        return;
    if (headerPress(mouse))
        return;
    pressAt(mouse, x, viewY + verticalScrollBar()->value());
}
