// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "DiffNote.hpp"
#include "MdRead.hpp"

#include <QFontMetrics>
#include <QPainter>

namespace {

constexpr int kCheckX = 10;
constexpr int kCheckSide = 22;
constexpr int kTitleX = kCheckX + kCheckSide + 8;

void drawTitle(QPainter &painter, const QFontMetrics &metrics, const QString &title, int width, int baseline)
{
    const QString shown = metrics.elidedText(title, Qt::ElideMiddle, qMax(0, width - kTitleX));
    const int name = shown.lastIndexOf(QLatin1Char('/')) + 1;
    const QString folder = shown.left(name);
    painter.setPen(kMuted);
    painter.drawText(kTitleX, baseline, folder);
    painter.setPen(kFile);
    painter.drawText(kTitleX + metrics.horizontalAdvance(folder), baseline, shown.mid(name));
}

void paintHeaderBar(QPainter &painter, const QRect &rect, const QFont &font)
{
    painter.fillRect(rect, kHeaderBg);
    painter.fillRect(rect.left(), rect.top(), 3, rect.height(), kAccent);
    painter.setFont(font);
}

} // namespace

// Lay out the header from the right and return the space left for the title.
int DiffCanvas::paintTrail(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file,
                           const QString &note, int baseline, bool rendered) const
{
    const int modes = markdownFile(file) ? modesWidth(font) : 0;
    int used = 12 + modes + paintCounts(painter, rect.adjusted(0, 0, -12 - modes, 0), file.adds, file.dels);
    used += drawLife(painter, rect, font, file, used);
    const QString size = fitNote(font, rect, note, used, kTitleX);
    drawNote(painter, rect, baseline, font, size, used);
    paintHeaderModes(painter, rect, font, file, rendered);
    return rect.width() - used - noteWidth(font, size);
}

QRect DiffCanvas::titleCheck(const QRect &header) const
{
    return QRect(header.left() + kCheckX, header.top() + (header.height() - kCheckSide) / 2, kCheckSide, kCheckSide);
}

void DiffCanvas::paintFileHeader(QPainter &painter, const QRect &rect, const FileDiff &file, int fileIndex,
                                 const QFont &font, bool hot)
{
    paintHeaderBar(painter, rect, font);
    const QFontMetrics metrics(font);
    const int baseline = rect.top() + (rect.height() - metrics.height()) / 2 + metrics.ascent();
    const int titleW = paintTrail(painter, rect, font, file, headerNote(fileIndex), baseline, renderedFile(fileIndex));
    paintReviewCheck(&painter, titleCheck(rect), hot, false, kText);
    drawTitle(painter, metrics, file.title(), titleW, baseline);
}

int DiffCanvas::modeAt(const QRect &header, int x, int y) const
{
    QFont headerFont = font();
    headerFont.setBold(true);
    if (modeRect(header, headerFont, false).contains(x, y))
        return 0;
    if (modeRect(header, headerFont, true).contains(x, y))
        return 1;
    return -1;
}

void DiffCanvas::paintHeaderBand(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    QFont headerFont = font();
    headerFont.setBold(true);
    paintFileHeader(painter, QRect(0, band.y, viewW, band.h), file, band.file, headerFont, band.file == m_checkFile);
}

