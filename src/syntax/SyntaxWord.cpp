// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

int afterSigil(const QString &text, int index, QChar ch)
{
    int cursor = index + 1;
    if (ch == QLatin1Char('@') && cursor < text.size() && text.at(cursor) == QLatin1Char('@'))
        ++cursor;
    return cursor;
}

int markEnd(const QString &text, int index, QChar ch, const Rule &rule)
{
    const int cursor = afterSigil(text, index, ch);
    if (cursor >= text.size() || !text.at(cursor).isLetter())
        return index;
    int end = cursor;
    while (end < text.size() && wordChar(text.at(end), rule))
        ++end;
    return end;
}

bool markChar(QChar ch)
{
    return ch == QLatin1Char('@') || ch == QLatin1Char('$') || ch == QLatin1Char(':');
}

bool scopeOp(const QString &text, int index, QChar ch)
{
    return ch == QLatin1Char(':') && index + 1 < text.size() && text.at(index + 1) == QLatin1Char(':');
}

} // namespace

int eatMark(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Marks) == 0)
        return index;
    const QChar ch = text.at(index);
    if (!markChar(ch) || scopeOp(text, index, ch))
        return index;
    const int end = markEnd(text, index, ch, rule);
    if (end == index)
        return index;
    const SynKind kind = ch == QLatin1Char(':') ? SynKind::Type : SynKind::Variable;
    addSpan(out, index, end, kind);
    return end;
}
