// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

// End of the JSON string that opens at a quote, or the text end when it never closes.
int jsonStringEnd(const QString &text, int index)
{
    for (int at = index + 1; at < text.size(); ++at) {
        if (text.at(at) == QLatin1Char('\\'))
            ++at;
        else if (text.at(at) == QLatin1Char('"'))
            return at + 1;
    }
    return text.size();
}

} // namespace

// A JSON string followed by ":" is an object key; every other string is a value.
int eatJson(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Json) == 0 || text.at(index) != QLatin1Char('"'))
        return index;
    const int end = jsonStringEnd(text, index);
    int at = end;
    while (at < text.size() && text.at(at).isSpace())
        ++at;
    const bool key = at < text.size() && text.at(at) == QLatin1Char(':');
    addSpan(out, index, end, key ? SynKind::Keyword : SynKind::String);
    return end;
}
