// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

// Whether a run is an object id: 24 uppercase letters or digits.
bool objectId(const QString &text, int start, int end)
{
    if (end - start != 24)
        return false;
    for (int at = start; at < end; ++at) {
        const QChar ch = text.at(at);
        if (!ch.isDigit() && !ch.isUpper())
            return false;
    }
    return true;
}

// Whether the text after a run is the "=" of an assignment.
bool keyAssign(const QString &text, int cursor)
{
    int at = cursor;
    while (at < text.size() && text.at(at).isSpace())
        ++at;
    return at < text.size() && text.at(at) == QLatin1Char('=');
}

} // namespace

// A 24-character uppercase run colors as an id, and a word before "=" as a key.
// Everything else scans as usual: isa values from the word table, quoted strings,
// numbers, and // or /* */ comments.
int eatPbx(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Pbx) == 0 || !wordChar(text.at(index), rule))
        return index;
    int end = index;
    while (end < text.size() && wordChar(text.at(end), rule))
        ++end;
    if (objectId(text, index, end)) {
        addSpan(out, index, end, SynKind::Number);
        return end;
    }
    if (!keyAssign(text, end))
        return index;
    addSpan(out, index, end, SynKind::Keyword);
    return end;
}
