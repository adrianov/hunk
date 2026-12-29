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

QFont modeFont(const QFont &font)
{
    QFont mode = font;
    mode.setBold(false);
    return mode;
}

int modeWidth(const QFont &font, const QString &text)
{
    return QFontMetrics(modeFont(font)).horizontalAdvance(text) + 16;
}

int modesWidth(const QFont &font)
{
    return modeWidth(font, QStringLiteral("Source")) + modeWidth(font, QStringLiteral("Rendered")) + 14;
}

QRect modeRect(const QRect &header, const QFont &font, bool rendered)
{
    const int high = 24;
    const int renderedW = modeWidth(font, QStringLiteral("Rendered"));
    const int width = rendered ? renderedW : modeWidth(font, QStringLiteral("Source"));
    const int x = header.right() - 8 - renderedW - (rendered ? 0 : width + 6);
    return QRect(x, header.top() + (header.height() - high) / 2, width, high);
}

void paintMode(QPainter &painter, const QRect &rect, const QFont &font, const QString &text, bool on)
{
    painter.setFont(modeFont(font));
    painter.setPen(on ? kBg : kMuted);
    painter.setBrush(on ? kAccent : Qt::NoBrush);
    painter.drawRoundedRect(rect.adjusted(0, 0, -1, -1), 4, 4);
    painter.drawText(rect, Qt::AlignCenter, text);
    painter.setBrush(Qt::NoBrush);
    painter.setFont(font);
}

void paintModes(QPainter &painter, const QRect &rect, const QFont &font, bool on)
{
    paintMode(painter, modeRect(rect, font, false), font, QStringLiteral("Source"), !on);
    paintMode(painter, modeRect(rect, font, true), font, QStringLiteral("Rendered"), on);
}

void paintFileModes(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file, bool on)
{
    if (markdownFile(file))
        paintModes(painter, rect, font, on);
}

// Lay out the header from the right and return the space left for the title.
int paintTrail(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file, const QString &note,
               int baseline, bool rendered)
{
    const int modes = markdownFile(file) ? modesWidth(font) : 0;
    int used = 12 + modes + paintCounts(painter, rect.adjusted(0, 0, -12 - modes, 0), file.adds, file.dels);
    used += drawLife(painter, rect, font, file, used);
    const QString size = fitNote(font, rect, note, used, kTitleX);
    drawNote(painter, rect, baseline, font, size, used);
    paintFileModes(painter, rect, font, file, rendered);
    return rect.width() - used - noteWidth(font, size);
}

} // namespace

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

