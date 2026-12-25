// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

// Whether the text after a leading KEY or dotted.KEY is the "=" of an assignment.
bool keyAssign(const QString &text, int cursor)
{
    int at = cursor;
    while (at < text.size() && text.at(at).isSpace())
        ++at;
    return at < text.size() && text.at(at) == QLatin1Char('=');
}

// End of a [table] or [[array]] header, just past its closing bracket or the line end.
int bracketEnd(const QString &text, int index)
{
    int end = text.indexOf(QLatin1Char(']'), index + 1);
    if (end < 0)
        return text.size();
    if (end + 1 < text.size() && text.at(end + 1) == QLatin1Char(']'))
        ++end;
    return end + 1;
}

// A leading [table] or [[array]] header colors whole as a type.
int eatTomlTable(const QString &text, int index, QList<SynSpan> *out)
{
    if (text.at(index) != QLatin1Char('['))
        return index;
    const int end = bracketEnd(text, index);
    addSpan(out, index, end, SynKind::Type);
    return end;
}

// A leading bare KEY = colors the key; quoted keys and the values after "="
// scan as strings and numbers as usual.
int eatTomlKey(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    int cursor = index;
    while (cursor < text.size()
           && (wordChar(text.at(cursor), rule) || text.at(cursor) == QLatin1Char('.')
               || text.at(cursor) == QLatin1Char('-')))
        ++cursor;
    if (cursor == index || !keyAssign(text, cursor))
        return index;
    addSpan(out, index, cursor, SynKind::Keyword);
    return cursor;
}

} // namespace

int eatToml(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Toml) == 0 || !text.left(index).trimmed().isEmpty())
        return index;
    if (const int next = eatTomlTable(text, index, out); next != index)
        return next;
    return eatTomlKey(text, index, rule, out);
}
