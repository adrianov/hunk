// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffColors.hpp"

#include <QPainter>

QColor kBg;
QColor kHeaderBg;
QColor kGutter;
QColor kText;
QColor kMuted;
QColor kFile;
QColor kAccent;
QColor kAddFg;
QColor kDelFg;
QColor kAddBg;
QColor kDelBg;
QColor kAddWord;
QColor kDelWord;
QColor kEmpty;
QColor kLine;
QColor kNote;
QColor kSynComment;
QColor kSynString;
QColor kSynNumber;
QColor kSynKeyword;
QColor kSynType;
QColor kSynMethod;
QColor kSynVariable;

QColor synColor(SynKind kind)
{
    switch (kind) {
    case SynKind::Comment:
        return kSynComment;
    case SynKind::String:
        return kSynString;
    case SynKind::Number:
        return kSynNumber;
    case SynKind::Keyword:
        return kSynKeyword;
    case SynKind::Type:
        return kSynType;
    case SynKind::Method:
        return kSynMethod;
    case SynKind::Variable:
        return kSynVariable;
    case SynKind::Strong:
    case SynKind::Emph:
    case SynKind::Strike:
    case SynKind::Plain:
        return kText;
    }
    return kText;
}

namespace {

struct HexSlot {
    QColor *color;
    const char *dark;
    const char *light;
};

const HexSlot kHex[] = {
    {&kBg, "#181b21", "#ffffff"},        {&kHeaderBg, "#282b33", "#edf1f7"}, {&kGutter, "#1f2127", "#f6f8fb"},
    {&kText, "#dee4ee", "#202938"},      {&kMuted, "#a1adbf", "#58667b"},    {&kFile, "#93c5fd", "#205da8"},
    {&kAccent, "#659dff", "#2563cf"},    {&kAddFg, "#60d69c", "#117343"},    {&kDelFg, "#ff858d", "#bb3045"},
    {&kEmpty, "#13161b", "#f1f4f8"},     {&kLine, "#383e4a", "#d8dee8"},     {&kNote, "#d3a5ff", "#9039ac"},
    {&kSynComment, "#92a890", "#006600"}, {&kSynString, "#efb08e", "#a31515"}, {&kSynNumber, "#b4d8a1", "#075e4c"},
    {&kSynKeyword, "#86b7ff", "#0000ff"}, {&kSynType, "#6bd5c2", "#1a5c70"},  {&kSynMethod, "#ead69d", "#6b5220"},
    {&kSynVariable, "#b8d9ff", "#001080"},
};

void paintHex(bool dark)
{
    for (const HexSlot &slot : kHex)
        *slot.color = QColor(QLatin1String(dark ? slot.dark : slot.light));
}

void paintMark(bool dark)
{
    kAddBg = QColor(34, 176, 109, dark ? 36 : 32);
    kDelBg = QColor(237, 76, 95, dark ? 33 : 28);
    kAddWord = QColor(34, 176, 109, dark ? 96 : 76);
    kDelWord = QColor(237, 76, 95, dark ? 90 : 68);
}

void drawCount(QPainter &painter, QRect &room, const QString &text, const QColor &color, int column)
{
    const int width = qMax(column, painter.fontMetrics().horizontalAdvance(text));
    painter.setPen(color);
    painter.drawText(room, Qt::AlignRight | Qt::AlignVCenter, text);
    room.setRight(room.right() - width - 8);
}

} // namespace

void useDiffColors(bool dark)
{
    paintHex(dark);
    paintMark(dark);
}

int paintCounts(QPainter &painter, const QRect &row, int adds, int dels, int column)
{
    QRect room = row;
    drawCount(painter, room, QStringLiteral("−%1").arg(dels), kDelFg, column);
    drawCount(painter, room, QStringLiteral("+%1").arg(adds), kAddFg, column);
    return row.width() - room.width();
}

void paintReviewCheck(QPainter *painter, const QRect &rect, bool hot, bool selected, const QColor &selectedInk)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    QColor fill = kAccent;
    fill.setAlpha(hot ? 48 : 0);
    const QColor ink = selected ? selectedInk : (hot ? kText : kMuted);
    painter->setPen(selected ? ink : (hot ? kAccent : kLine));
    painter->setBrush(fill);
    painter->drawRoundedRect(rect.adjusted(2, 2, -2, -2), 5, 5);
    painter->setPen(ink);
    painter->drawText(rect, Qt::AlignCenter, QStringLiteral("✓"));
    painter->restore();
}
