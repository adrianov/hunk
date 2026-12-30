// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

bool scmChar(QChar ch, bool pred)
{
    if (ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('-'))
        return true;
    if (pred)
        return ch == QLatin1Char('?') || ch == QLatin1Char('!');
    return ch == QLatin1Char('.');
}

int scmEnd(const QString &text, int index, bool pred)
{
    int end = index + 1;
    if (end >= text.size() || !text.at(end).isLetter())
        return index;
    while (end < text.size() && scmChar(text.at(end), pred))
        ++end;
    return end;
}

} // namespace

// A query capture is "@name" or "@name.kind"; a predicate is "#name?" or "#name!".
int eatScm(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Scm) == 0)
        return index;
    const QChar ch = text.at(index);
    const bool pred = ch == QLatin1Char('#');
    if (ch != QLatin1Char('@') && !pred)
        return index;
    const int end = scmEnd(text, index, pred);
    if (end == index)
        return index;
    addSpan(out, index, end, pred ? SynKind::Keyword : SynKind::Type);
    return end;
}
