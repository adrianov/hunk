// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

bool nameChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('-') || ch == QLatin1Char('_')
        || ch == QLatin1Char(':') || ch == QLatin1Char('.');
}

int nameEnd(const QString &text, int at)
{
    int cursor = at;
    while (cursor < text.size() && nameChar(text.at(cursor)))
        ++cursor;
    return cursor;
}

int skipSpaces(const QString &text, int at, int stop)
{
    while (at < stop && text.at(at).isSpace())
        ++at;
    return at;
}

// Index of the value start after "=", or -1 when the attribute has none before the tag ends.
int valueAt(const QString &text, int index, int stop)
{
    const int eq = skipSpaces(text, index, stop);
    if (eq >= stop || text.at(eq) != QLatin1Char('='))
        return -1;
    const int at = skipSpaces(text, eq + 1, stop);
    return at < stop ? at : -1;
}

// Index after the closing quote, or the tag end when the quote never closes on this line.
int quotedEnd(const QString &text, int at, int stop)
{
    const int close = text.indexOf(text.at(at), at + 1);
    return close < 0 || close >= stop ? stop : close + 1;
}

// A bare value runs until whitespace or the tag end: charset=utf-8.
int bareEnd(const QString &text, int at, int stop)
{
    int cursor = at;
    while (cursor < stop && !text.at(cursor).isSpace() && text.at(cursor) != QLatin1Char('>'))
        ++cursor;
    return cursor;
}

// Colors the "= value" after an attribute name and returns the index past it.
int attrValue(const QString &text, int index, int stop, QList<SynSpan> *out)
{
    const int at = valueAt(text, index, stop);
    if (at < 0)
        return index;
    const QChar quote = text.at(at);
    const int end = quote == QLatin1Char('"') || quote == QLatin1Char('\'') ? quotedEnd(text, at, stop)
                                                                            : bareEnd(text, at, stop);
    addSpan(out, at, end, SynKind::String);
    return end;
}

} // namespace

// Attribute names color as types: class, data-x, @click.stop, v-on:keyup. Their quoted or
// bare values color as strings.
void colorAttrs(const QString &text, int from, int stop, QList<SynSpan> *out)
{
    int index = from;
    while (index < stop) {
        const QChar ch = text.at(index);
        const int start = ch == QLatin1Char('@') || ch == QLatin1Char(':') ? index + 1 : index;
        const int end = nameEnd(text, start);
        if (!ch.isLetter() && end == start) {
            ++index;
            continue;
        }
        addSpan(out, index, end, SynKind::Type);
        index = attrValue(text, end, stop, out);
    }
}
