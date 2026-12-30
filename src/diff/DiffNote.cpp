// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffNote.hpp"

#include "DiffColors.hpp"

#include <QFontMetrics>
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

struct LifeGrid {
    QString createdWho;
    QString createdDay;
    QString createdClock;
    QString editedWho;
    QString editedDay;
    QString editedClock;
    int whoW = 0;
    int dayW = 0;
    int clockW = 0;
    int gapW = 0;
    int whenW = 0;
};

bool lifeSide(const QString &who, const QString &day)
{
    return !who.isEmpty() || !day.isEmpty();
}

void fillLifeText(LifeGrid &grid, const FileDiff &file)
{
    grid.createdWho = file.createdBy;
    grid.createdDay = lifeDay(file.createdAt);
    grid.createdClock = lifeClock(file.createdAt);
    if (file.createdAt == file.editedAt)
        return;
    grid.editedWho = file.editedBy == file.createdBy ? QString() : file.editedBy;
    grid.editedDay = lifeDay(file.editedAt);
    grid.editedClock = lifeClock(file.editedAt);
}

void fillLifeWidth(LifeGrid &grid, const QFontMetrics &metrics)
{
    grid.whoW = qMax(metrics.horizontalAdvance(grid.createdWho), metrics.horizontalAdvance(grid.editedWho));
    grid.dayW = qMax(metrics.horizontalAdvance(grid.createdDay), metrics.horizontalAdvance(grid.editedDay));
    grid.clockW = qMax(metrics.horizontalAdvance(grid.createdClock), metrics.horizontalAdvance(grid.editedClock));
    grid.whenW = grid.dayW + grid.clockW;
    if (grid.dayW > 0 && grid.clockW > 0)
        grid.gapW = metrics.horizontalAdvance(QLatin1Char(' '));
    grid.whenW += grid.gapW;
}

LifeGrid lifeGrid(const QFontMetrics &metrics, const FileDiff &file)
{
    LifeGrid grid;
    fillLifeText(grid, file);
    fillLifeWidth(grid, metrics);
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
    const QString day = created ? grid.createdDay : grid.editedDay;
    const QString clock = created ? grid.createdClock : grid.editedClock;
    if (!lifeSide(who, day))
        return;
    painter.drawText(x, baseline, metrics.horizontalAdvance(who) <= grid.whoW
                                      ? who
                                      : metrics.elidedText(who, Qt::ElideRight, grid.whoW));
    const int right = x + width;
    painter.drawText(right - metrics.horizontalAdvance(clock), baseline, clock);
    painter.drawText(right - grid.clockW - grid.gapW - metrics.horizontalAdvance(day), baseline, day);
}

int lifeRows(const LifeGrid &grid)
{
    return lifeSide(grid.createdWho, grid.createdDay) && lifeSide(grid.editedWho, grid.editedDay) ? 2 : 1;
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
