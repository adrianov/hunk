// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include <QFontMetrics>

namespace {

// Highest line number on either side, including unchanged rows the diff later folds.
int fileMaxLine(const FileDiff &file)
{
    int maxLine = 0;
    for (const DiffRow &row : file.rows)
        maxLine = qMax(maxLine, qMax(row.leftNum, row.rightNum));
    return maxLine;
}

int blameDateWidth(const QFontMetrics &metrics, const BlameFile &file, QHash<QString, int> &seen)
{
    int width = 0;
    for (const BlameLine &line : file.lines) {
        if (line.date.isEmpty())
            continue;
        int dateW = seen.value(line.date, -1);
        if (dateW < 0) {
            dateW = metrics.horizontalAdvance(line.date);
            seen.insert(line.date, dateW);
        }
        width = qMax(width, dateW);
    }
    return width;
}

int sidesDateWidth(const QFontMetrics &metrics, const BlameSides &sides)
{
    QHash<QString, int> seen;
    return qMax(blameDateWidth(metrics, sides.left, seen), blameDateWidth(metrics, sides.right, seen));
}

void fillBlameDates(const QFontMetrics &metrics, const QHash<QString, BlameSides> &blame, QHash<QString, int> &dateOf)
{
    for (auto it = blame.cbegin(); it != blame.cend(); ++it) {
        if (!dateOf.contains(it.key()))
            dateOf.insert(it.key(), sidesDateWidth(metrics, it.value()));
    }
}

int widestBlameDate(const QHash<QString, int> &dateOf)
{
    int width = 0;
    for (int dateW : dateOf)
        width = qMax(width, dateW);
    return width;
}

} // namespace

// Two digits up to line 99, then one more digit at 100, 1000, and so on.
int DiffCanvas::gutterPixels(int maxLine) const
{
    int n = qMax(99, maxLine);
    int digits = 1;
    while (n >= 10) {
        n /= 10;
        ++digits;
    }
    return m_digitW * digits + 22;
}

void DiffCanvas::measureGutters()
{
    const int digit = QFontMetrics(m_mono).horizontalAdvance(QLatin1Char('0'));
    if (digit > 0 && digit != m_digitW) {
        m_digitW = digit;
        m_viewW = -1;
    }
    m_gutterOf.resize(m_doc.files.size());
    m_gutterW = gutterPixels(0);
    for (int file = 0; file < m_doc.files.size(); ++file) {
        m_gutterOf[file] = gutterPixels(fileMaxLine(m_doc.files.at(file)));
        m_gutterW = qMax(m_gutterW, m_gutterOf.at(file));
    }
}

// Both panes share one date column, sized to the dates on screen.
void DiffCanvas::measureBlame()
{
    QFont blameFont = font();
    blameFont.setFeature(QFont::Tag("tnum"), 1);
    if (blameFont != m_blameFont)
        m_blameDateOf.clear();
    m_blameFont = blameFont;
    const QFontMetrics metrics(m_blameFont);
    fillBlameDates(metrics, m_blame, m_blameDateOf);
    m_blameDateW = widestBlameDate(m_blameDateOf) + metrics.horizontalAdvance(QLatin1Char(' '));
    const int autoW = m_blameDateW + metrics.horizontalAdvance(QStringLiteral("00000000 *")) + 12;
    m_blameW = clampBlame(m_blameUser > 0 ? m_blameUser : autoW);
}

int DiffCanvas::clampBlame(int width) const
{
    const int minW = m_blameDateW + 12;
    const int viewW = qMax(1, viewport()->width());
    int pane = viewW;
    for (const FileDiff &file : m_doc.files) {
        if (file.singlePane())
            continue;
        const int split = pairSplit(viewW);
        pane = qMin(split, viewW - split);
        break;
    }
    return qBound(minW, width, qMax(minW, pane - m_gutterW - 24));
}

void DiffCanvas::setBlameWidth(int width)
{
    const int next = qMax(0, width);
    if (next == m_blameUser)
        return;
    m_blameUser = next;
    const int before = m_blameW;
    measureBlame();
    if (m_blameW != before && !m_blame.isEmpty())
        relayoutBlame();
}

int DiffCanvas::gutterAt(int file) const
{
    if (file >= 0 && file < m_doc.files.size() && m_doc.files.at(file).rows.isEmpty())
        return 0;
    if (file >= 0 && file < m_gutterOf.size())
        return m_gutterOf.at(file);
    return m_gutterW;
}

int DiffCanvas::blameWidth(const QString &path) const
{
    return m_blame.contains(path) ? m_blameW : 0;
}

int DiffCanvas::sideMargin(int file) const
{
    if (file < 0 || file >= m_doc.files.size())
        return gutterAt(file);
    return gutterAt(file) + blameWidth(m_doc.files.at(file).path());
}

int DiffCanvas::sideMargin(const QString &path) const
{
    return sideMargin(fileNamed(m_doc, path));
}
