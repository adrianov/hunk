// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffNote.hpp"

#include "DiffColors.hpp"

#include <QDateTime>
#include <QFontMetrics>
#include <QLocale>
#include <QPainter>

namespace {

constexpr int kLifeGap = 8;
constexpr int kTitleX = 40;

QFont noteFont(const QFont &font)
{
    QFont timeFont = font;
    timeFont.setBold(false);
    return timeFont;
}

QString whenText(qint64 when)
{
    if (when <= 0)
        return {};
    return QLocale::system().toString(QDateTime::fromMSecsSinceEpoch(when), QLocale::ShortFormat);
}

struct LifeGrid {
    QString createdWho;
    QString createdWhen;
    QString editedWho;
    QString editedWhen;
    int whoW = 0;
    int whenW = 0;
};

bool lifeSide(const QString &who, const QString &when)
{
    return !who.isEmpty() || !when.isEmpty();
}

LifeGrid lifeGrid(const QFontMetrics &metrics, const FileDiff &file)
{
    LifeGrid grid;
    grid.createdWho = file.createdBy;
    grid.createdWhen = whenText(file.createdAt);
    grid.editedWho = file.editedBy;
    grid.editedWhen = whenText(file.editedAt);
    grid.whoW = qMax(metrics.horizontalAdvance(grid.createdWho), metrics.horizontalAdvance(grid.editedWho));
    grid.whenW = qMax(metrics.horizontalAdvance(grid.createdWhen), metrics.horizontalAdvance(grid.editedWhen));
    return grid;
}

int gridWidth(const LifeGrid &grid)
{
    int width = grid.whoW;
    if (grid.whoW > 0 && grid.whenW > 0)
        width += kLifeGap;
    return width + grid.whenW;
}

void drawLifeRow(QPainter &painter, int x, int baseline, const QFontMetrics &metrics, const LifeGrid &grid, int width,
                 bool created)
{
    const QString who = created ? grid.createdWho : grid.editedWho;
    const QString when = created ? grid.createdWhen : grid.editedWhen;
    if (!lifeSide(who, when))
        return;
    painter.drawText(x, baseline, metrics.elidedText(who, Qt::ElideRight, grid.whoW));
    painter.drawText(x + width - metrics.horizontalAdvance(when), baseline, when);
}

int lifeRows(const LifeGrid &grid)
{
    return lifeSide(grid.createdWho, grid.createdWhen) && lifeSide(grid.editedWho, grid.editedWhen) ? 2 : 1;
}

int lifeRoom(const QRect &rect, const QFont &font, const FileDiff &file, int statsW, int lifeFull)
{
    const int avail = qMax(0, rect.width() - statsW - 16);
    const int titleNeed = kTitleX + QFontMetrics(font).horizontalAdvance(file.title());
    const int beside = avail - titleNeed;
    if (lifeFull <= beside)
        return beside;
    return avail - qMin(titleNeed, avail / 2);
}

int lifeTop(const QRect &rect, const QFontMetrics &metrics, int rows)
{
    return rect.top() + (rect.height() - rows * metrics.height()) / 2 + metrics.ascent();
}

void paintLifeRows(QPainter &painter, const QRect &rect, const QFontMetrics &metrics, const LifeGrid &grid, int statsW,
                   int width)
{
    const int top = lifeTop(rect, metrics, lifeRows(grid));
    const int x = rect.right() - statsW - 12 - width;
    drawLifeRow(painter, x, top, metrics, grid, width, true);
    drawLifeRow(painter, x, top + (lifeRows(grid) - 1) * metrics.height(), metrics, grid, width, false);
}

} // namespace

int noteWidth(const QFont &font, const QString &when)
{
    if (when.isEmpty())
        return 0;
    return QFontMetrics(noteFont(font)).horizontalAdvance(when) + 16;
}

QString fitNote(const QFont &font, const QRect &rect, const QString &when, int statsW, int titleX)
{
    const int room = qMax(0, rect.width() - statsW - titleX - 48);
    return QFontMetrics(noteFont(font)).elidedText(when, Qt::ElideMiddle, room);
}

void drawNote(QPainter &painter, const QRect &rect, int baseline, const QFont &font, const QString &when, int statsW)
{
    if (when.isEmpty())
        return;
    const QFont timeFont = noteFont(font);
    painter.setFont(timeFont);
    painter.setPen(kMuted);
    const int width = QFontMetrics(timeFont).horizontalAdvance(when);
    painter.drawText(rect.right() - statsW - 12 - width, baseline, when);
    painter.setFont(font);
}

int drawLife(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file, int statsW)
{
    const QFont timeFont = noteFont(font);
    const QFontMetrics metrics(timeFont);
    LifeGrid grid = lifeGrid(metrics, file);
    // Keep the full author names while the file name still fits beside them.
    const int room = lifeRoom(rect, font, file, statsW, gridWidth(grid));
    grid.whoW = qBound(0, room - grid.whenW - kLifeGap, grid.whoW);
    const int width = gridWidth(grid);
    if (width <= 0 || width > room)
        return 0;
    painter.setFont(timeFont);
    painter.setPen(kMuted);
    paintLifeRows(painter, rect, metrics, grid, statsW, width);
    painter.setFont(font);
    return width + 16;
}
