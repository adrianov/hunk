// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include <QApplication>
#include <QCursor>
#include <QProxyStyle>
#include <QResizeEvent>
#include <QScrollBar>
#include <QStyle>
#include <QWheelEvent>

namespace {

class SolidBars : public QProxyStyle {
public:
    using QProxyStyle::QProxyStyle;
    int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget,
                  QStyleHintReturn *data) const override
    {
        if (hint == SH_ScrollBar_Transient)
            return 0;
        return QProxyStyle::styleHint(hint, option, widget, data);
    }
    int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override
    {
        if (metric == PM_ScrollView_ScrollBarOverlap)
            return 0;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
};

} // namespace

void DiffCanvas::keepBars()
{
    static SolidBars bars(qApp->style());
    setStyle(&bars);
    verticalScrollBar()->setStyle(&bars);
    horizontalScrollBar()->setStyle(&bars);
}

void DiffCanvas::showFile(int file)
{
    hidePicZoom();
    ensureFile(file);
    for (const Band &band : m_bands) {
        if (band.file == file) {
            verticalScrollBar()->setValue(band.y);
            return;
        }
    }
}

void DiffCanvas::showRow(int file, int row, bool oldSide)
{
    m_selFile = file;
    m_selRow = row;
    m_selOld = oldSide;
    ensureFile(file);
    revealRow(file, row);
    for (const Band &band : m_bands) {
        if (band.kind == Band::Row && bandHere(band, file, row, oldSide)) {
            verticalScrollBar()->setValue(qMax(0, band.y - (m_headerH + 8)));
            break;
        }
    }
    viewport()->update();
}

int DiffCanvas::scrollTop() const
{
    return verticalScrollBar()->value();
}

// Input recency window for reload deferral: a wheel flick keeps arriving for a beat.
constexpr int kBusyWindow = 1200;

bool DiffCanvas::interacting() const
{
    return m_busyClock.isValid() && m_busyClock.elapsed() < kBusyWindow;
}

// Scrollbar drags and arrow steps mark the pane as user-driven too.
void DiffCanvas::noteInteract()
{
    m_busyClock.start();
}

// Wheel and mouse input mark the pane as user-driven: a quiet reload that lands while
// the user is reading waits for a pause instead of re-rendering under the pointer.
void DiffCanvas::wheelEvent(QWheelEvent *event)
{
    m_busyClock.start();
    stopBlameTip();
    QAbstractScrollArea::wheelEvent(event);
}

// A lazy load above the reading position moves everything below it: guessRows and
// the real height never agree. Shift the scrollbar by the same delta so the visible
// content keeps its place.
void DiffCanvas::keepScroll(int top, int delta)
{
    QScrollBar *bar = verticalScrollBar();
    if (top < bar->value())
        bar->setValue(bar->value() + delta);
}

// The file the panel follows, and where its band starts, so a quiet reload can keep it in place.
QString DiffCanvas::visiblePath(int *bandTop) const
{
    *bandTop = -1;
    if (m_lastFile < 0 || m_lastFile >= m_doc.files.size())
        return {};
    for (const Band &band : m_bands) {
        if (band.file == m_lastFile) {
            *bandTop = band.y;
            break;
        }
    }
    return m_doc.files.at(m_lastFile).path();
}

void DiffCanvas::scrollToAnchor(const QString &path, int offset, int fallback)
{
    if (path.isEmpty())
        return;
    int file = fileNamed(m_doc, path);
    if (file < 0) {
        // The anchored file is gone (moved to trash, renamed or deleted outside):
        // land on the file that took its place instead of the top of the list.
        // An empty doc or a missing band falls through the loop without scrolling.
        if (fallback < 0)
            return;
        file = qBound(0, fallback, m_doc.files.size() - 1);
        offset = 0;
        m_lastFile = -1;
    }
    for (const Band &band : m_bands) {
        if (band.file == file) {
            verticalScrollBar()->setValue(band.y + offset);
            return;
        }
    }
}

void DiffCanvas::setScrollTop(int y)
{
    verticalScrollBar()->setValue(y);
}

void DiffCanvas::updateVertical(int viewH)
{
    verticalScrollBar()->setPageStep(viewH);
    verticalScrollBar()->setSingleStep(m_rowH);
    verticalScrollBar()->setRange(0, qMax(0, m_docH - viewH));
}

void DiffCanvas::updateScroll()
{
    updateVertical(qMax(1, viewport()->height()));
}

void DiffCanvas::showEvent(QShowEvent *event)
{
    QAbstractScrollArea::showEvent(event);
    attachMdViews();
}

void DiffCanvas::resizeEvent(QResizeEvent *event)
{
    QAbstractScrollArea::resizeEvent(event);
    placePicZoom();
    updateScroll();
    placeMdViews();
    viewport()->update();
    const int blameWas = m_blameW;
    measureBlame();
    if ((qMax(1, viewport()->width()) != m_viewW || m_blameW != blameWas) && !m_doc.files.isEmpty())
        m_wrapTimer.start();
}

int DiffCanvas::fileAt(int y) const
{
    int file = -1;
    for (const Band &band : m_bands) {
        if (band.y <= y)
            file = band.file;
    }
    return file;
}

bool DiffCanvas::headerStuck(int scrollY) const
{
    int headerY = -1;
    for (const Band &band : m_bands) {
        if (band.kind == Band::Header && band.y <= scrollY)
            headerY = band.y;
    }
    return headerY >= 0 && headerY < scrollY;
}

int DiffCanvas::nextHeaderY(int file) const
{
    bool after = false;
    for (const Band &band : m_bands) {
        if (band.kind != Band::Header)
            continue;
        if (after)
            return band.y;
        if (band.file == file)
            after = true;
    }
    return -1;
}

int DiffCanvas::stickyTop(int scrollY) const
{
    if (!headerStuck(scrollY))
        return 0;
    const int next = nextHeaderY(fileAt(scrollY));
    if (next < 0)
        return 0;
    const int viewY = next - scrollY;
    return viewY < m_headerH ? viewY - m_headerH : 0;
}

int DiffCanvas::pointFile() const
{
    const QPoint pos = viewport()->mapFromGlobal(QCursor::pos());
    if (!viewport()->rect().contains(pos))
        return -1;
    const int scroll = verticalScrollBar()->value();
    const int y = stickyZone(pos.y(), scroll) ? scroll : pos.y() + scroll;
    return fileAt(y);
}

void DiffCanvas::emitVisibleFile()
{
    if (m_bands.isEmpty())
        return;
    int file = pointFile();
    if (file < 0) {
        const int scrollY = verticalScrollBar()->value();
        file = fileAt(scrollY + (headerStuck(scrollY) ? m_headerH : 0) + 2);
    }
    if (file < 0 || file == m_lastFile)
        return;
    m_lastFile = file;
    emit fileScrolled(file);
}
