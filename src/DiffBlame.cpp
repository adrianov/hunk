// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "GitBlame.hpp"

#include <QFontMetrics>
#include <QPainter>
#include <QTextDocument>

namespace {

QColor blameTint(const QString &hash, int tone)
{
    const bool dark = kBg.lightness() < 128;
    if (hash.isEmpty() || hash.startsWith(QLatin1String("0000000")))
        return dark ? QColor(70, 70, 40, 160) : QColor(255, 250, 200, 220);
    QColor color;
    color.setHsv((tone % kBlameTones) * (360 / kBlameTones), dark ? 70 : 95, dark ? 85 : 235, dark ? 180 : 220);
    return color;
}

QString blameTip(const BlameLine &line)
{
    QString tip = line.label;
    if (!line.summary.isEmpty())
        tip += QLatin1Char('\n') + line.summary;
    return tip.isEmpty() ? tip : Qt::convertFromPlainText(tip);
}

void paintBlameLabel(QPainter &painter, const QFont &font, const QRect &rect, const QString &label)
{
    if (label.isEmpty())
        return;
    painter.setFont(font);
    painter.setPen(kMuted);
    painter.drawText(rect, Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(font).elidedText(label, Qt::ElideRight, rect.width()));
}

} // namespace

int DiffCanvas::blameWidth() const
{
    return m_blame.isEmpty() ? 0 : m_blameW;
}

int DiffCanvas::sideMargin(bool oldSide) const
{
    return m_gutterW + (oldSide ? 0 : blameWidth());
}

const BlameLine *DiffCanvas::blameAt(const QString &path, int number) const
{
    if (number <= 0)
        return nullptr;
    const auto found = m_blame.constFind(path);
    if (found == m_blame.cend() || number >= found->lines.size())
        return nullptr;
    const BlameLine &line = found->lines.at(number);
    return line.hash.isEmpty() ? nullptr : &line;
}

void DiffCanvas::relayoutBlame(bool wider)
{
    if (!wider) {
        viewport()->update();
        return;
    }
    const int y = scrollTop();
    rebuild();
    setScrollTop(y);
}

void DiffCanvas::setBlame(const QString &path, const BlameFile &blame)
{
    if (path.isEmpty())
        return;
    const bool wasEmpty = m_blame.isEmpty();
    BlameFile ready = blame;
    fillBlameLabels(&ready);
    m_blame.insert(path, ready);
    relayoutBlame(wasEmpty);
}

void DiffCanvas::clearBlame(const QString &path)
{
    if (!m_blame.remove(path))
        return;
    relayoutBlame(m_blame.isEmpty());
}

void DiffCanvas::clearAllBlame()
{
    if (m_blame.isEmpty())
        return;
    m_blame.clear();
    relayoutBlame(true);
}

bool DiffCanvas::blameHit(const FileDiff &file, int x) const
{
    if (blameWidth() <= 0)
        return false;
    bool left = false;
    const int origin = sideOrigin(file.singlePane(), x, &left);
    if (left)
        return false;
    const int local = x - origin;
    return local >= m_gutterW && local < m_gutterW + blameWidth();
}

void DiffCanvas::hoverBlame(const Band *band, int x)
{
    QString tip;
    if (band && band->kind == Band::Row && band->file >= 0 && band->file < m_doc.files.size()) {
        const FileDiff &file = m_doc.files.at(band->file);
        const BlameLine *line = blameHit(file, x) ? blameAt(file.path(), file.rows.at(band->row).rightNum) : nullptr;
        if (line)
            tip = blameTip(*line);
    }
    if (toolTip() != tip)
        setToolTip(tip);
}

void DiffCanvas::paintBlame(QPainter &painter, int cellX, int top, int height, int number, const QString &path)
{
    const int width = blameWidth();
    const BlameLine *line = blameAt(path, number);
    if (width <= 0 || !line)
        return;
    const int left = cellX + m_gutterW;
    painter.fillRect(left, top, width, height, blameTint(line->hash, line->tone));
    paintBlameLabel(painter, m_mono, QRect(left + 6, top, width - 10, height), line->label);
}
