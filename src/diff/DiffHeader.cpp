// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "DiffNote.hpp"

#include <QFontMetrics>
#include <QPainter>

namespace {

struct StatText {
    QString plus;
    QString minus;
    int plusW = 0;
    int minusW = 0;
};

StatText measureStats(const QFontMetrics &metrics, const FileDiff &file)
{
    StatText stat;
    stat.plus = QStringLiteral("+%1").arg(file.adds);
    stat.minus = QStringLiteral("−%1").arg(file.dels);
    stat.plusW = metrics.horizontalAdvance(stat.plus);
    stat.minusW = metrics.horizontalAdvance(stat.minus);
    return stat;
}

int headerBaseline(const QRect &rect, const QFontMetrics &metrics)
{
    return rect.top() + (rect.height() - metrics.height()) / 2 + metrics.ascent();
}

void drawStats(QPainter &painter, const QRect &rect, int baseline, const StatText &stat)
{
    painter.setPen(kDelFg);
    painter.drawText(rect.right() - 12 - stat.minusW, baseline, stat.minus);
    painter.setPen(kAddFg);
    painter.drawText(rect.right() - 24 - stat.minusW - stat.plusW, baseline, stat.plus);
}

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

int paintTrail(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file, const QString &note,
               int statsW, int baseline)
{
    const int lifeW = drawLife(painter, rect, font, file, statsW);
    const QString size = fitNote(font, rect, note, statsW + lifeW, kTitleX);
    drawNote(painter, rect, baseline, font, size, statsW + lifeW);
    return lifeW + noteWidth(font, size);
}

void paintLabelBar(QPainter &painter, const QRect &bar, int split)
{
    painter.fillRect(bar, kGutter);
    painter.setPen(kLine);
    painter.drawLine(bar.bottomLeft(), bar.bottomRight());
    if (split)
        painter.drawLine(split, bar.top(), split, bar.bottom());
    painter.setPen(kMuted);
}

void drawLabel(QPainter &painter, const QRect &pane, const QString &text)
{
    const QRect room = pane.adjusted(12, 0, -4, 0);
    painter.drawText(room, Qt::AlignLeft | Qt::AlignVCenter,
                     painter.fontMetrics().elidedText(text, Qt::ElideMiddle, room.width()));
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
    const StatText stat = measureStats(metrics, file);
    const int statsW = stat.plusW + stat.minusW + 28;
    const int baseline = headerBaseline(rect, metrics);
    drawStats(painter, rect, baseline, stat);
    const int trailW = paintTrail(painter, rect, font, file, headerNote(fileIndex), statsW, baseline);
    paintReviewCheck(&painter, titleCheck(rect), hot, false, kText);
    drawTitle(painter, metrics, file.title(), rect.width() - statsW - trailW, baseline);
}

void DiffCanvas::paintHeaderBand(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    QFont headerFont = font();
    headerFont.setBold(true);
    paintFileHeader(painter, QRect(0, band.y, viewW, band.h), file, band.file, headerFont, band.file == m_checkFile);
}

void DiffCanvas::paintLabels(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    const QRect bar(0, band.y, viewW, band.h);
    const int split = file.singlePane() ? 0 : pairSplit(viewW);
    paintLabelBar(painter, bar, split);
    painter.setFont(font());
    if (!split) {
        drawLabel(painter, bar, file.paneLabel(m_rightLabel));
        return;
    }
    drawLabel(painter, {0, band.y, split, band.h}, QStringLiteral("Before  ·  %1").arg(m_leftLabel));
    drawLabel(painter, {split, band.y, viewW - split, band.h}, QStringLiteral("After  ·  %1").arg(m_rightLabel));
}

