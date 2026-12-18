// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

bool divideAfter(QChar ch)
{
    return ch.isLetterOrNumber() || QStringLiteral("_)]}<").contains(ch);
}

// A "/" after a value is division, after "<" a closing tag, and "/>" or "/=" never a regex.
// Only "scan /x/", with a space before the slash and none after, opens one after a value.
bool regexStart(const QString &text, int index)
{
    const QStringView head = QStringView(text).left(index).trimmed();
    if (head.isEmpty() || !divideAfter(head.back()))
        return true;
    return text.at(index - 1).isSpace() && !QStringLiteral(" \t=>").contains(text.mid(index + 1, 1));
}

// Index after the closing "/", or -1 when the line has none. A "/" inside [...] does not close.
int regexEnd(const QString &text, int index)
{
    bool inClass = false;
    for (int cursor = index + 1; cursor < text.size(); ++cursor) {
        const QChar ch = text.at(cursor);
        if (ch == QLatin1Char('\\'))
            ++cursor;
        else if (ch == QLatin1Char('[') || ch == QLatin1Char(']'))
            inClass = ch == QLatin1Char('[');
        else if (ch == QLatin1Char('/') && !inClass)
            return cursor + 1;
    }
    return -1;
}

int flagSpan(const QString &text, int end, int piece, QList<SynSpan> *out)
{
    while (end < text.size() && text.at(end).isLetter())
        ++end;
    addSpan(out, piece, end, SynKind::String);
    return end;
}

int plainRegex(const QString &text, int index, QList<SynSpan> *out)
{
    const int end = regexEnd(text, index);
    if (end < 0)
        return index;
    return flagSpan(text, end, index, out);
}

// A backslash or #{...} is not pattern text. Returns the same cursor for an ordinary character.
int stepSpecial(const QString &text, int cursor, int *piece, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if (text.at(cursor) == QLatin1Char('\\'))
        return cursor + (cursor + 1 < text.size() ? 2 : 1);
    if (!QStringView(text).sliced(cursor).startsWith(u"#{"))
        return cursor;
    addSpan(out, *piece, cursor + 2, SynKind::String);
    const int end = codeEnd(text, cursor + 2, rule, scan, out);
    *piece = end;
    return end;
}

// A bracket updates the character class. A slash outside one ends the regex, after its flags.
int classSlash(const QString &text, int cursor, int piece, bool *inClass, QList<SynSpan> *out)
{
    const QChar ch = text.at(cursor);
    if (ch == QLatin1Char('[') || ch == QLatin1Char(']')) {
        *inClass = ch == QLatin1Char('[');
        return -1;
    }
    if (*inClass || ch != QLatin1Char('/'))
        return -1;
    return flagSpan(text, cursor + 1, piece, out);
}

// Ruby #{...} is code, like a double-quoted string. Returns the index after flags, or -1 if it never closes.
int rubyRegex(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    int piece = index;
    bool inClass = false;
    for (int cursor = index + 1; cursor < text.size();) {
        const int next = stepSpecial(text, cursor, &piece, rule, scan, out);
        if (next != cursor) {
            cursor = next;
            continue;
        }
        const int end = classSlash(text, cursor, piece, &inClass, out);
        if (end >= 0)
            return end;
        ++cursor;
    }
    return -1;
}

} // namespace

// A Ruby or JavaScript regex literal such as /id="([^"]+)"/i, so its quotes do not open a string.
// Ruby #{...} inside it is code, so hover and Command-click reach that name. An unclosed "/" is left alone.
int eatRegex(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if ((rule.flags & Regex) == 0 || text.at(index) != QLatin1Char('/') || !regexStart(text, index))
        return index;
    if ((rule.flags & RubyId) == 0)
        return plainRegex(text, index, out);
    QList<SynSpan> local;
    Scan copy = *scan;
    const int end = rubyRegex(text, index, rule, &copy, &local);
    if (end < 0)
        return index;
    *scan = copy;
    out->append(local);
    return end;
}
