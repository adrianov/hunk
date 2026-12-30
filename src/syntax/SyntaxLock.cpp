// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

int skipSpace(const QString &text, int index)
{
    while (index < text.size() && text.at(index).isSpace())
        ++index;
    return index;
}

bool nameChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('-') || ch == QLatin1Char('.');
}

int nameEnd(const QString &text, int index)
{
    int end = index;
    while (end < text.size() && nameChar(text.at(end)))
        ++end;
    if (end < text.size() && text.at(end) == QLatin1Char('!'))
        ++end;
    return end;
}

bool sectionLine(const QString &text)
{
    if (text.isEmpty() || !text.at(0).isUpper())
        return false;
    for (const QChar ch : text) {
        if (!ch.isUpper() && ch != QLatin1Char(' '))
            return false;
    }
    return true;
}

int paintRest(const QString &text, int start, SynKind kind, QList<SynSpan> *out)
{
    if (start < text.size())
        addSpan(out, start, text.size(), kind);
    return text.size();
}

int eatKey(const QString &text, int index, QList<SynSpan> *out)
{
    const int end = nameEnd(text, index);
    if (end == index || end >= text.size() || text.at(end) != QLatin1Char(':'))
        return index;
    addSpan(out, index, end, SynKind::Keyword);
    return paintRest(text, skipSpace(text, end + 1), SynKind::String, out);
}

int eatParen(const QString &text, int index, QList<SynSpan> *out)
{
    const int open = skipSpace(text, index);
    if (open >= text.size() || text.at(open) != QLatin1Char('('))
        return index;
    const int close = text.indexOf(QLatin1Char(')'), open + 1);
    const int end = close < 0 ? text.size() : close + 1;
    addSpan(out, open, end, SynKind::String);
    return end;
}

int eatSpec(const QString &text, int index, QList<SynSpan> *out)
{
    const int name = nameEnd(text, index);
    if (name == index)
        return index;
    addSpan(out, index, name, SynKind::Variable);
    const int after = eatParen(text, name, out);
    return paintRest(text, skipSpace(text, after), SynKind::String, out);
}

int eatLockLine(const QString &text, int index, QList<SynSpan> *out)
{
    if (index == 0 && sectionLine(text))
        return paintRest(text, 0, SynKind::Type, out);
    if (text.at(index).isDigit())
        return paintRest(text, index, SynKind::Number, out);
    if (const int next = eatKey(text, index, out); next != index)
        return next;
    return eatSpec(text, index, out);
}

} // namespace

// A Bundler lockfile: section headers, keys, gem names, versions, and overrides.
int eatLock(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & GemLock) == 0 || !text.left(index).trimmed().isEmpty())
        return index;
    const QChar ch = text.at(index);
    // Override lines use quotes and symbols; the shared scanner colors those.
    if (ch == QLatin1Char('#') || ch == QLatin1Char('"') || ch == QLatin1Char(':'))
        return index;
    return eatLockLine(text, index, out);
}
