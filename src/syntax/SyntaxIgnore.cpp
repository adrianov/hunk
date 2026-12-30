// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

// A gitignore or dockerignore line: a leading ! is a keyword, and the pattern is a string.
int eatIgnore(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & GitIgnore) == 0 || index != 0 || text.isEmpty())
        return index;
    if (text.at(0) == QLatin1Char('#'))
        return index;
    int start = 0;
    if (text.at(0) == QLatin1Char('!')) {
        addSpan(out, 0, 1, SynKind::Keyword);
        start = 1;
    }
    if (start < text.size())
        addSpan(out, start, text.size(), SynKind::String);
    return text.size();
}
