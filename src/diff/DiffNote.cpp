// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffNote.hpp"

#include "DiffColors.hpp"

#include <QFontMetrics>
#include <QPainter>

namespace {

QFont noteFont(const QFont &font)
{
    QFont timeFont = font;
    timeFont.setBold(false);
    return timeFont;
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
