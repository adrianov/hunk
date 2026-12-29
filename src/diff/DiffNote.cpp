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

QString lifeLabel(const QString &verb, const QString &who, qint64 at)
{
    if (at <= 0 && who.isEmpty())
        return {};
    return who.isEmpty() ? verb : verb + QStringLiteral(" by");
}

struct LifeGrid {
    QString createdLabel;
    QString createdWho;
    QString createdWhen;
    QString editedLabel;
    QString editedWho;
    QString editedWhen;
    int labelW = 0;
    int whoW = 0;
    int whenW = 0;
};

void fillSide(LifeGrid *grid, bool created, const QString &who, qint64 at)
{
    const QString verb = created ? QStringLiteral("Created") : QStringLiteral("Modified");
    if (created) {
        grid->createdLabel = lifeLabel(verb, who, at);
        grid->createdWho = who;
        grid->createdWhen = whenText(at);
        return;
    }
    grid->editedLabel = lifeLabel(verb, who, at);
    grid->editedWho = who;
    grid->editedWhen = whenText(at);
}

LifeGrid lifeGrid(const QFontMetrics &metrics, const FileDiff &file)
{
    LifeGrid grid;
    fillSide(&grid, true, file.createdBy, file.createdAt);
    fillSide(&grid, false, file.editedBy, file.editedAt);
    grid.labelW = qMax(metrics.horizontalAdvance(grid.createdLabel), metrics.horizontalAdvance(grid.editedLabel));
    grid.whoW = qMax(metrics.horizontalAdvance(grid.createdWho), metrics.horizontalAdvance(grid.editedWho));
    grid.whenW = qMax(metrics.horizontalAdvance(grid.createdWhen), metrics.horizontalAdvance(grid.editedWhen));
    return grid;
}

int gridWidth(const LifeGrid &grid)
{
    int width = grid.labelW;
    if (grid.whoW > 0)
        width += kLifeGap + grid.whoW;
    if (grid.whenW > 0)
        width += kLifeGap + grid.whenW;
    return width;
}

int whoX(const LifeGrid &grid, int x)
{
    return x + grid.labelW + kLifeGap;
}

int whenX(const LifeGrid &grid, int x)
{
    return grid.whoW > 0 ? whoX(grid, x) + grid.whoW + kLifeGap : x + grid.labelW + kLifeGap;
}

void drawLifeRow(QPainter &painter, int x, int baseline, const LifeGrid &grid, bool created)
{
    const QString label = created ? grid.createdLabel : grid.editedLabel;
    if (label.isEmpty())
        return;
    painter.drawText(x, baseline, label);
    painter.drawText(whoX(grid, x), baseline, created ? grid.createdWho : grid.editedWho);
    painter.drawText(whenX(grid, x), baseline, created ? grid.createdWhen : grid.editedWhen);
}

int lifeRows(const LifeGrid &grid)
{
    return grid.createdLabel.isEmpty() || grid.editedLabel.isEmpty() ? 1 : 2;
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
    drawLifeRow(painter, x, top, grid, true);
    drawLifeRow(painter, x, top + (lifeRows(grid) - 1) * metrics.height(), grid, false);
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
    const LifeGrid grid = lifeGrid(QFontMetrics(timeFont), file);
    const int width = gridWidth(grid);
    if (width <= 0)
        return 0;
    painter.setFont(timeFont);
    painter.setPen(kMuted);
    paintLifeRows(painter, rect, QFontMetrics(timeFont), grid, statsW, width);
    painter.setFont(font);
    return width + 16;
}
