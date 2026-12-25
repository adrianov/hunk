// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

// One \escape colors as a variable.
int eatManEscape(const QString &text, int index, QList<SynSpan> *out)
{
    if (text.at(index) != QLatin1Char('\\') || index + 1 >= text.size())
        return index;
    addSpan(out, index, index + 2, SynKind::Variable);
    return index + 2;
}

bool requestChar(QChar ch)
{
    return ch == QLatin1Char('.') || ch == QLatin1Char('\'');
}

int lettersEnd(const QString &text, int at)
{
    while (at < text.size() && text.at(at).isLetter())
        ++at;
    return at;
}

// A leading request like .TH colors as a keyword; the ".\" comment line colors
// through the line-comment rule instead.
int eatManRequest(const QString &text, int index, QList<SynSpan> *out)
{
    if (!requestChar(text.at(index)))
        return index;
    if (!text.left(index).trimmed().isEmpty())
        return index;
    if (text.sliced(index).startsWith(QLatin1String(".\"")))
        return index;
    const int at = lettersEnd(text, index + 1);
    addSpan(out, index, at, SynKind::Keyword);
    return at;
}

} // namespace

// A man page: leading roff requests color as keywords, and \\escapes as variables.
int eatMan(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Man) == 0)
        return index;
    if (const int next = eatManEscape(text, index, out); next != index)
        return next;
    return eatManRequest(text, index, out);
}
