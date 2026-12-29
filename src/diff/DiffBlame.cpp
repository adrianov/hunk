// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "GitBlame.hpp"

#include <QAction>
#include <QFontMetrics>
#include <QMenu>
#include <QPainter>

namespace {

void paintBlameBand(QPainter &painter, QRect band, int tone)
{
    // Alternate cool and warm hues, with amber reserved for worktree edits.
    static constexpr int hues[] = {215, 154, 284, 20, 187, 348, 246, 90, 318, 43};
    static_assert(std::size(hues) == kBlameTones);
    // A 13° shift fills the gaps without repeating a hue in the first 100 tones.
    const int hue = (hues[tone % kBlameTones] + 13 * (tone / kBlameTones)) % 360;
    const bool dark = kBg.lightness() < 128;
    QColor color = QColor::fromHsl(hue, dark ? 165 : 155, dark ? 160 : 100, dark ? 86 : 68);
    painter.fillRect(band, color);
    band.setWidth(2);
    color.setAlpha(255);
    painter.fillRect(band, color);
}

void paintBlameLabel(QPainter &painter, QRect rect, int dateWidth, const BlameLine &line)
{
    constexpr int align = Qt::AlignLeft | Qt::AlignAbsolute | Qt::AlignVCenter;
    painter.setPen(kText);
    painter.drawText(rect, align, line.date);
    rect.setLeft(rect.left() + dateWidth);
    const QFontMetrics metrics = painter.fontMetrics();
    const QString mark = line.newest ? QStringLiteral(" *") : QString();
    const int room = rect.width() - metrics.horizontalAdvance(mark);
    painter.drawText(rect, align, metrics.elidedText(line.author, Qt::ElideRight, room) + mark);
}

} // namespace

const BlameLine *DiffCanvas::blameAt(const QString &path, int number, bool oldSide) const
{
    if (number <= 0)
        return nullptr;
    const auto found = m_blame.constFind(path);
    if (found == m_blame.cend())
        return nullptr;
    const BlameFile &file = oldSide ? found->left : found->right;
    if (number >= file.lines.size())
        return nullptr;
    const BlameLine &line = file.lines.at(number);
    return line.hash.isEmpty() ? nullptr : &line;
}

void DiffCanvas::relayoutBlame()
{
    const int y = scrollTop();
    dropPieces();
    rebuild();
    setScrollTop(y);
}

void DiffCanvas::applyBlameWidth(const QString &path, bool spanChanged)
{
    if (spanChanged) {
        relayoutBlame();
        return;
    }
    const int index = fileNamed(m_doc, path);
    if (index < 0 || index >= m_doc.files.size()) {
        viewport()->update();
        return;
    }
    for (DiffRow &row : m_doc.files[index].rows) {
        row.leftPiece.clear();
        row.rightPiece.clear();
    }
    const int y = scrollTop();
    relayoutFile(index);
    setScrollTop(y);
    publishLayout();
}

void DiffCanvas::awaitBlame(const QString &path)
{
    m_blameWait.insert(path);
}

void DiffCanvas::setBlame(const QString &path, const BlameSides &blame)
{
    if (path.isEmpty())
        return;
    m_blameWait.remove(path);
    BlameSides ready = blame;
    fillBlameLabels(ready);
    m_blame.insert(path, ready);
    m_blameDateOf.remove(path);
    measureBlame();
    applyBlameWidth(path, true);
}

void DiffCanvas::clearBlame(const QString &path)
{
    m_blameWait.remove(path);
    if (!m_blame.remove(path))
        return;
    m_blameDateOf.remove(path);
    stopBlameTip();
    measureBlame();
    applyBlameWidth(path, true);
}

void DiffCanvas::clearAllBlame()
{
    m_blameWait.clear();
    stopBlameTip();
    if (m_blame.isEmpty())
        return;
    m_blame.clear();
    m_blameDateOf.clear();
    measureBlame();
    relayoutBlame();
}

bool DiffCanvas::blameHit(const FileDiff &file, int x, bool *oldSide) const
{
    const int width = blameWidth(file.path());
    if (width <= 0)
        return false;
    bool left = false;
    const int origin = sideOrigin(file.singlePane(), x, &left);
    if (oldSide)
        *oldSide = left;
    const int local = x - origin;
    const int margin = sideMargin(file.path());
    return local >= margin - width && local < margin;
}

const BlameLine *DiffCanvas::blameLineAt(const Band *band, int x) const
{
    if (!band || band->file < 0 || band->file >= m_doc.files.size())
        return nullptr;
    const FileDiff &file = m_doc.files.at(band->file);
    bool oldSide = false;
    if (!blameHit(file, x, &oldSide))
        return nullptr;
    if (band->kind == Band::Note)
        return file.rows.isEmpty() ? blameAt(file.path(), 1, oldSide) : nullptr;
    if (band->kind != Band::Row)
        return nullptr;
    const DiffRow &row = file.rows.at(band->row);
    return blameAt(file.path(), oldSide ? row.leftNum : row.rightNum, oldSide);
}

void DiffCanvas::hoverBlame(const Band *band, int x)
{
    const BlameLine *line = blameLineAt(band, x);
    if (!line) {
        dropBlameTip();
        return;
    }
    setToolTip(QString());
    keepBlameTip(*line);
}

void DiffCanvas::paintBlame(QPainter &painter, int cellX, int top, int height, int number, int file, const QString &path,
                            bool oldSide)
{
    const BlameLine *line = blameAt(path, number, oldSide);
    if (!line)
        return;
    const int left = cellX + gutterAt(file);
    paintBlameBand(painter, {left, top, m_blameW, height}, line->tone);
    painter.setFont(m_blameFont);
    paintBlameLabel(painter, {left + 8, top, m_blameW - 12, m_rowH}, m_blameDateW, *line);
}

QAction *DiffCanvas::addBlameAction(QMenu *menu, const QString &path)
{
    if (path.isEmpty())
        return nullptr;
    menu->addSeparator();
    const bool on = m_blame.contains(path) || m_blameWait.contains(path);
    return menu->addAction(on ? QStringLiteral("Hide Git Blame") : QStringLiteral("Show Git Blame"));
}
