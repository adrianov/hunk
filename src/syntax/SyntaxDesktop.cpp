// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

bool keyChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('-') || ch == QLatin1Char('_');
}

int localeEnd(const QString &text, int index)
{
    if (index >= text.size() || text.at(index) != QLatin1Char('['))
        return index;
    const int close = text.indexOf(QLatin1Char(']'), index + 1);
    return close < 0 ? index : close + 1;
}

int keyEnd(const QString &text, int index)
{
    const int start = index;
    while (index < text.size() && keyChar(text.at(index)))
        ++index;
    return index == start ? start : localeEnd(text, index);
}

int eatSection(const QString &text, int index, QList<SynSpan> *out)
{
    if (text.at(index) != QLatin1Char('['))
        return index;
    const int close = text.indexOf(QLatin1Char(']'), index + 1);
    const int end = close < 0 ? text.size() : close + 1;
    addSpan(out, index, end, SynKind::Type);
    return end;
}

int skipSpace(const QString &text, int index)
{
    while (index < text.size() && text.at(index).isSpace())
        ++index;
    return index;
}

int eatAssign(const QString &text, int index, QList<SynSpan> *out)
{
    const int key = keyEnd(text, index);
    const int eq = skipSpace(text, key);
    if (key == index || eq >= text.size() || text.at(eq) != QLatin1Char('='))
        return index;
    addSpan(out, index, key, SynKind::Keyword);
    const int value = skipSpace(text, eq + 1);
    if (value < text.size())
        addSpan(out, value, text.size(), SynKind::String);
    return text.size();
}

} // namespace

// A desktop entry: [group] as a type, Key= as a keyword, and the value as a string.
int eatDesktop(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Desktop) == 0 || !text.left(index).trimmed().isEmpty())
        return index;
    if (const int next = eatSection(text, index, out); next != index)
        return next;
    return eatAssign(text, index, out);
}
