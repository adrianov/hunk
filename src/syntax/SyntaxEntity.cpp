// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

int nameEnd(const QString &text, int at)
{
    int cursor = at;
    while (cursor < text.size() && text.at(cursor).isLetterOrNumber())
        ++cursor;
    return cursor;
}

// End of an &name; or &#39; entity, or -1: capped at 10 characters so prose & stays plain.
int entityEnd(const QString &text, int index)
{
    int cursor = index + 1;
    if (cursor < text.size() && text.at(cursor) == QLatin1Char('#'))
        ++cursor;
    const int name = nameEnd(text, cursor);
    if (name == cursor || name - index > 10 || name >= text.size() || text.at(name) != QLatin1Char(';'))
        return -1;
    return name + 1;
}

} // namespace

// &amp; and &#39; in text color as numbers, like other constants; a lone & stays plain.
int eatEntity(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Html) == 0 || text.at(index) != QLatin1Char('&'))
        return index;
    const int end = entityEnd(text, index);
    if (end < 0)
        return index;
    addSpan(out, index, end, SynKind::Number);
    return end;
}
