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

int DiffCanvas::gutterAt(int file) const
{
    if (file >= 0 && file < m_gutterOf.size())
        return m_gutterOf.at(file);
    return m_gutterW;
}

int DiffCanvas::gutterWidth(const QString &path) const
{
    return gutterAt(fileNamed(m_doc, path));
}
