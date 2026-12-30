// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "ManText.hpp"

namespace {

QString fontTag(QChar font, bool open)
{
    if (font == QLatin1Char('B'))
        return open ? QStringLiteral("<b>") : QStringLiteral("</b>");
    if (font == QLatin1Char('I'))
        return open ? QStringLiteral("<i>") : QStringLiteral("</i>");
    return {};
}

QString setFont(QString *font, QChar next)
{
    const QChar prev = font->isEmpty() ? QChar() : font->at(0);
    *font = (next == QLatin1Char('R') || next == QLatin1Char('P')) ? QString() : QString(next);
    return fontTag(prev, false) + fontTag(next, true);
}

QString plainEscape(QChar ch)
{
    if (ch == QLatin1Char('e'))
        return QStringLiteral("\\");
    if (ch == QLatin1Char('-'))
        return QStringLiteral("-");
    if (QStringLiteral("&^|").contains(ch))
        return {};
    return QString(ch).toHtmlEscaped();
}

QChar fontName(const QString &text, int *at)
{
    if (text.at(*at + 1) == QLatin1Char('(') && *at + 2 < text.size())
        ++*at;
    return text.at(++*at);
}

QString takeEscape(const QString &text, int *at, QString *font)
{
    if (*at + 1 >= text.size())
        return QStringLiteral("\\");
    const QChar ch = text.at(++*at);
    if (ch != QLatin1Char('f') || *at + 1 >= text.size())
        return plainEscape(ch);
    return setFont(font, fontName(text, at));
}

} // namespace

QString manText(const QString &text, QString *font)
{
    QString html;
    for (int at = 0; at < text.size(); ++at) {
        if (text.at(at) == QLatin1Char('\\'))
            html += takeEscape(text, &at, font);
        else
            html += QString(text.at(at)).toHtmlEscaped();
    }
    return html;
}

QString manFont(const QString &text, QChar font, QString *state)
{
    QString html = setFont(state, font);
    html += manText(text, state);
    html += setFont(state, QLatin1Char('R'));
    return html;
}

QChar manAlt(const QString &macro, int index)
{
    const QChar second = macro.size() > 1 ? macro.at(1) : QLatin1Char('R');
    return index % 2 == 0 ? macro.at(0) : second;
}

bool manFontMacro(const QString &macro)
{
    return QStringLiteral(" B I BR RB IR RI BI IB ").contains(QLatin1Char(' ') + macro + QLatin1Char(' '));
}
