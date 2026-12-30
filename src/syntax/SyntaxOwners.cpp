// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

bool ownerChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('-') || ch == QLatin1Char('/');
}

int ownerEnd(const QString &text, int index)
{
    int end = index + 1;
    while (end < text.size() && ownerChar(text.at(end)))
        ++end;
    return end;
}

int tokenEnd(const QString &text, int index)
{
    int end = index;
    while (end < text.size() && !text.at(end).isSpace())
        ++end;
    return end;
}

int paintToken(const QString &text, int at, QList<SynSpan> *out)
{
    if (text.at(at) == QLatin1Char('@')) {
        const int end = ownerEnd(text, at);
        addSpan(out, at, end, SynKind::Variable);
        return end;
    }
    const int end = tokenEnd(text, at);
    const bool mail = text.mid(at, end - at).contains(QLatin1Char('@'));
    addSpan(out, at, end, mail ? SynKind::Variable : SynKind::String);
    return end;
}

void paintOwners(const QString &text, QList<SynSpan> *out)
{
    for (int at = 0; at < text.size();) {
        if (text.at(at).isSpace())
            ++at;
        else if (text.at(at) == QLatin1Char('#')) {
            addSpan(out, at, text.size(), SynKind::Comment);
            return;
        } else
            at = paintToken(text, at, out);
    }
}

} // namespace

// A CODEOWNERS line: the path pattern is a string, and each owner is a variable.
int eatOwners(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & CodeOwners) == 0 || index != 0 || text.isEmpty())
        return index;
    if (text.at(0) == QLatin1Char('#'))
        return index;
    paintOwners(text, out);
    return text.size();
}
