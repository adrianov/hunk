// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffSyntax.hpp"
#include "Syntax.hpp"

#include <oclero/qlementine/style/QlementineStyle.hpp>

#include <QApplication>
#include <QFontDatabase>
#include <QMetaType>
#include <QFontMetrics>
#include <QScrollBar>

namespace {

int paneText(int pane, int gutter)
{
    const int width = pane - gutter - 16;
    return width > 0 ? width : 1;
}

int visualLines(const QList<Piece> &pieces)
{
    int lines = 0;
    for (const Piece &piece : pieces)
        lines += piece.newLine ? 1 : 0;
    return lines > 0 ? lines : 1;
}

} // namespace

DiffCanvas::DiffCanvas(QWidget *parent)
    : QAbstractScrollArea(parent)
{
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    viewport()->setMouseTracking(true);
    viewport()->setAttribute(Qt::WA_OpaquePaintEvent);
    ensureFont();
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_wrapTimer.setSingleShot(true);
    m_wrapTimer.setInterval(100);
    connect(&m_wrapTimer, &QTimer::timeout, this, &DiffCanvas::rebuild);
    armHover();
    wireScrollbar();
    qApp->installEventFilter(this);
    qRegisterMetaType<RevertPick>();
}

// Scrollbar movement follows the pane, and dragging or stepping the bar never reaches
// wheelEvent, so the bar itself marks the pane as user-driven.
void DiffCanvas::wireScrollbar()
{
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, &DiffCanvas::onScroll);
    connect(verticalScrollBar(), &QScrollBar::sliderPressed, this, &DiffCanvas::noteInteract);
    connect(verticalScrollBar(), &QScrollBar::sliderMoved, this, &DiffCanvas::noteInteract);
    connect(verticalScrollBar(), &QScrollBar::actionTriggered, this, &DiffCanvas::noteInteract);
}

void DiffCanvas::ensureFont()
{
    m_mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    int px = 13;
    if (const auto *style = qobject_cast<const oclero::qlementine::QlementineStyle *>(qApp->style()))
        px = style->theme().fontMonospace.pixelSize();
    if (px > 0)
        m_mono.setPixelSize(px);
    const QFontMetrics metrics(m_mono);
    m_rowH = metrics.height() + 4;
    m_gutterW = metrics.horizontalAdvance(QStringLiteral("00000")) + 22;
    m_blameW = metrics.horizontalAdvance(QStringLiteral("Yesterday Mmmmmmmmmm *")) + 16;
}

void DiffCanvas::setMessage(const QString &text)
{
    m_wrapTimer.stop();
    m_message = text;
    m_doc = {};
    m_skip.clear();
    m_open.clear();
    m_wrapW.clear();
    m_viewW = -1;
    m_bands.clear();
    m_docH = 0;
    m_selFile = m_selRow = m_hoverFile = m_hoverRow = m_checkFile = m_lastFile = -1;
    clearAllBlame();
    clearMark();
    stopDef();
    updateScroll();
    viewport()->update();
}

void DiffCanvas::setDoc(const DiffDoc &doc, const QString &leftLabel, const QString &rightLabel, const QSet<int> &skip,
                        const QString &anchor, int anchorOffset)
{
    if (m_laying) {
        m_waitDoc = doc;
        m_waitLeft = leftLabel;
        m_waitRight = rightLabel;
        m_waitSkip = skip;
        m_waitAnchor = anchor;
        m_waitOffset = anchorOffset;
        m_docWait = true;
        return;
    }
    m_laying = true;
    m_uiClock.invalidate();
    holdPaint(true);
    applyDoc(doc, leftLabel, rightLabel, skip);
    layBands();
    scrollToAnchor(anchor, anchorOffset);
    holdPaint(false);
    m_laying = false;
    if (takeWait())
        return;
    if (m_layAgain) {
        m_layAgain = false;
        rebuild();
        return;
    }
    publishLayout();
}

void DiffCanvas::setSearch(const QString &text)
{
    if (text == m_search)
        return;
    m_search = text;
    if (!m_message.isEmpty() || m_doc.files.isEmpty()) {
        viewport()->update();
        return;
    }
    const int y = scrollTop();
    rebuild();
    setScrollTop(y);
}

void DiffCanvas::setSkipped(const QSet<int> &files)
{
    if (m_skip == files || m_doc.files.isEmpty())
        return;
    const int y = scrollTop();
    m_skip = files;
    rebuild();
    setScrollTop(y);
}

void DiffCanvas::wrapRow(DiffRow *row, bool single, const QString &path)
{
    const int width = m_viewW > 0 ? m_viewW : 1;
    const int margin = sideMargin(path);
    if (single) {
        row->leftPiece.clear();
        row->rightPiece = sidePieces(row->rightText, row->rightSpans, row->rightSyn, m_mono, paneText(width, margin));
        return;
    }
    const int left = pairSplit(width);
    row->leftPiece = sidePieces(row->leftText, row->leftSpans, row->leftSyn, m_mono, paneText(left, margin));
    row->rightPiece =
        sidePieces(row->rightText, row->rightSpans, row->rightSyn, m_mono, paneText(width - left, margin));
}

int DiffCanvas::rowHeight(const DiffRow &row, bool single) const
{
    const int lines = single ? visualLines(row.rightPiece) : qMax(visualLines(row.leftPiece), visualLines(row.rightPiece));
    return lines * m_rowH;
}

// This file's heading is the markdown title bar, so the canvas does not draw another. -1 draws them again.
void DiffCanvas::barFile(int file)
{
    if (file == m_barFile)
        return;
    m_barFile = file;
    rebuild();
}

void DiffCanvas::addFileBands(int fileIndex, int *y)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    if (!barHeads(fileIndex)) {
        m_bands.push_back(Band{Band::Header, fileIndex, -1, *y, m_headerH});
        *y += m_headerH;
    }
    m_bands.push_back(Band{Band::Labels, fileIndex, -1, *y, m_labelH});
    *y += m_labelH;
    if (file.binary || file.rows.isEmpty()) {
        const int high = noteHigh(fileIndex);
        m_bands.push_back(Band{Band::Note, fileIndex, -1, *y, high});
        *y += high;
    } else {
        addRowBands(fileIndex, y);
    }
    *y += 16;
}

void DiffCanvas::rebuild()
{
    if (m_laying) {
        m_layAgain = true;
        return;
    }
    m_laying = true;
    m_uiClock.invalidate();
    holdPaint(true);
    layBands();
    holdPaint(false);
    m_laying = false;
    if (takeWait())
        return;
    if (m_layAgain) {
        m_layAgain = false;
        rebuild();
        return;
    }
    publishLayout();
}
