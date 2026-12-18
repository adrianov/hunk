// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

bool leadOnly(const QString &text, int index)
{
    return text.left(index).trimmed().isEmpty();
}

int skipString(const QString &text, int index)
{
    const QChar quote = text.at(index);
    for (int cursor = index + 1; cursor < text.size(); ++cursor) {
        if (text.at(cursor) == QLatin1Char('\\')) {
            ++cursor;
            continue;
        }
        if (text.at(cursor) == quote)
            return cursor + 1;
    }
    return text.size();
}

int spacedEqual(const QString &text, int from)
{
    for (int at = from; at + 1 < text.size(); ++at) {
        const QChar ch = text.at(at);
        if (ch == QLatin1Char('"') || ch == QLatin1Char('\'')) {
            at = skipString(text, at) - 1;
            continue;
        }
        if (ch.isSpace() && text.at(at + 1) == QLatin1Char('='))
            return at + 1;
    }
    return -1;
}

int slimOutput(const QString &text, int from)
{
    if (from < text.size() && text.at(from) == QLatin1Char('='))
        return from;
    return spacedEqual(text, from);
}

int markRuby(const QString &text, int markAt, int markLen, QList<SynSpan> *out)
{
    addSpan(out, markAt, markAt + markLen, SynKind::Keyword);
    colorRuby(text, markAt + markLen, text.size(), out);
    return text.size();
}

int tagEnd(const QString &text, int index)
{
    int cursor = index + 1;
    while (cursor < text.size()) {
        const QChar ch = text.at(cursor);
        if (!ch.isLetterOrNumber() && ch != QLatin1Char('_') && ch != QLatin1Char('-') && ch != QLatin1Char(':'))
            break;
        ++cursor;
    }
    return cursor;
}

int tagRuby(const QString &text, int index, QList<SynSpan> *out)
{
    const int cursor = tagEnd(text, index);
    addSpan(out, index, cursor, SynKind::Keyword);
    const int outAt = slimOutput(text, cursor);
    if (outAt >= 0) {
        const int mark = outAt + 1 < text.size() && text.at(outAt + 1) == QLatin1Char('=') ? 2 : 1;
        return markRuby(text, outAt, mark, out);
    }
    if (text.indexOf(QLatin1Char('='), cursor) >= 0)
        colorRuby(text, cursor, text.size(), out);
    return text.size();
}

bool textLead(QChar ch)
{
    return ch == QLatin1Char('|') || ch == QLatin1Char('\'');
}

bool tagLead(QChar ch)
{
    return ch.isLetter() || ch == QLatin1Char('_') || ch == QLatin1Char('#') || ch == QLatin1Char('.');
}

int codeLead(const QString &text, int index, QList<SynSpan> *out)
{
    const QChar ch = text.at(index);
    if (QStringView(text).sliced(index).startsWith(u"=="))
        return markRuby(text, index, 2, out);
    if (ch == QLatin1Char('=') || ch == QLatin1Char('-'))
        return markRuby(text, index, 1, out);
    return -1;
}

int leadSlim(const QString &text, int index, QList<SynSpan> *out)
{
    const QChar ch = text.at(index);
    if (ch == QLatin1Char('/')) {
        addSpan(out, index, text.size(), SynKind::Comment);
        return text.size();
    }
    if (textLead(ch))
        return text.size();
    if (const int code = codeLead(text, index, out); code >= 0)
        return code;
    if (tagLead(ch))
        return tagRuby(text, index, out);
    return index;
}

} // namespace

int eatSlim(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Slim) == 0 || !leadOnly(text, index))
        return index;
    return leadSlim(text, index, out);
}
