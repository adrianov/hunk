// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "MdRead.hpp"

#include <QFontMetrics>
#include <QPainter>

namespace {

QFont modeFont(const QFont &font)
{
    QFont mode = font;
    mode.setBold(false);
    return mode;
}

int segmentWidth(const QFont &font)
{
    const QFontMetrics metrics(modeFont(font));
    return qMax(metrics.horizontalAdvance(QStringLiteral("Source")), metrics.horizontalAdvance(QStringLiteral("Rendered")))
        + 20;
}

void paintModeChrome(QPainter &painter, const QRect &all, const QRect &pick, int split)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(kAccent);
    painter.drawRoundedRect(pick.adjusted(1, 1, -1, -1), 4, 4);
    painter.setPen(kLine);
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(all.adjusted(0, 0, -1, -1), 5, 5);
    painter.drawLine(split, all.top() + 3, split, all.bottom() - 3);
}

void paintModeText(QPainter &painter, const QRect &rect, const QString &text, bool on)
{
    painter.setPen(on ? kBg : kMuted);
    painter.drawText(rect, Qt::AlignCenter, text);
}

} // namespace

int DiffCanvas::modesWidth(const QFont &font) const
{
    return segmentWidth(font) * 2 + 8;
}

QRect DiffCanvas::modeRect(const QRect &header, const QFont &font, bool rendered) const
{
    const int high = 22;
    const int width = segmentWidth(font);
    const int x = header.right() - 8 - (rendered ? width : width * 2);
    return QRect(x, header.top() + (header.height() - high) / 2, width, high);
}

void DiffCanvas::paintHeaderModes(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file,
                                  bool on) const
{
    if (!markdownFile(file))
        return;
    const QRect source = modeRect(rect, font, false);
    const QRect rendered = modeRect(rect, font, true);
    paintModeChrome(painter, source.united(rendered), on ? rendered : source, rendered.left());
    painter.setFont(modeFont(font));
    paintModeText(painter, source, QStringLiteral("Source"), !on);
    paintModeText(painter, rendered, QStringLiteral("Rendered"), on);
    painter.setFont(font);
}
