// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangLex.hpp"

namespace {

// Blanks the quoted literal opening at *i through its closer, escape pairs
// whole.
void blankAt(QString *out, int *i)
{
    const QChar quote = out->at(*i);
    for (++*i; *i < out->size(); ++*i) {
        if (out->at(*i) == QLatin1Char('\\')) {
            if (*i + 1 < out->size())
                (*out)[++*i] = QLatin1Char(' ');
            continue;
        }
        if (out->at(*i) == quote)
            return;
        (*out)[*i] = QLatin1Char(' ');
    }
}

// Blanks the backquote literal opening at `i`, keeping it open past the line
// when no closer sits on it. Returns the scan position past the literal.
int rawTail(QString *out, int i, bool *raw)
{
    const int close = out->indexOf(QLatin1Char('`'), i + 1);
    const int stop = close < 0 ? out->size() : close + 1;
    for (int at = i; at < stop; ++at)
        (*out)[at] = QLatin1Char(' ');
    if (close < 0 && raw)
        *raw = true;
    return stop;
}

// Blanks the /* comment opening at `i`; `block` stays open when no close sits
// on the line. Returns the scan position past the comment.
int blockTail(QString *out, int i, bool *block)
{
    const int end = out->indexOf(QLatin1String("*/"), i + 2);
    const int stop = end < 0 ? out->size() : end + 2;
    for (int at = i; at < stop; ++at)
        (*out)[at] = QLatin1Char(' ');
    if (block)
        *block = end < 0;
    return stop;
}

// Blanks through an open block's close on this line; -1 when it stays open.
int closeBlock(QString *out, int i, bool *block)
{
    const int end = out->indexOf(QLatin1String("*/"), i);
    const int stop = end < 0 ? out->size() : end + 2;
    for (int at = i; at < stop; ++at)
        (*out)[at] = QLatin1Char(' ');
    if (end < 0)
        return -1;
    *block = false;
    return stop;
}

// Blanks the // comment from `i` on; nothing after it counts.
int lineTail(QString *out, int i)
{
    for (int at = i; at < out->size(); ++at)
        (*out)[at] = QLatin1Char(' ');
    return out->size();
}

// Skips an open block comment or open raw literal at `i` when present.
// Returns the next scan position, -1 when the line ends inside it, or `i`
// itself when no state is open.
int skipOpenState(QString *out, int i, bool *raw, bool *block)
{
    if (block && *block)
        return closeBlock(out, i, block);
    if (raw && *raw) {
        *raw = out->at(i) != QLatin1Char('`');
        (*out)[i] = QLatin1Char(' ');
        return i + 1;
    }
    return i;
}

// Blanks the quoted literal opening at `i`. Returns the scan position past it.
int quoteToken(QString *out, int i)
{
    blankAt(out, &i);
    return i + 1;
}

// The scan position past the // or /* starting at `i`, or -1 for neither.
int slashToken(QString *out, int i, bool *block)
{
    const QChar next = out->at(i + 1);
    if (next == QLatin1Char('/'))
        return lineTail(out, i);
    if (next == QLatin1Char('*'))
        return blockTail(out, i, block);
    return -1;
}

// Blanks the literal or comment starting at `i`, else moves past one
// character. Returns the next scan position; a line comment ends the line.
int blankToken(QString *out, int i, bool *raw, bool *block)
{
    const QChar ch = out->at(i);
    if (ch == QLatin1Char('`'))
        return rawTail(out, i, raw);
    if (ch == QLatin1Char('"') || ch == QLatin1Char('\''))
        return quoteToken(out, i);
    if (ch == QLatin1Char('/') && i + 1 < out->size()) {
        const int next = slashToken(out, i, block);
        if (next >= 0)
            return next;
    }
    return i + 1;
}

// Blanks literals and /* */ comment text in one pass, so a quote inside a
// comment and a comment after code both scan right; `raw` and `block` carry
// an open literal or comment across lines.
void langBlank(QString *out, bool *raw, bool *block)
{
    int i = 0;
    while (i < out->size()) {
        int next = skipOpenState(out, i, raw, block);
        if (next < 0)
            return;
        if (next == i)
            next = blankToken(out, i, raw, block);
        if (next >= out->size())
            return;
        i = next;
    }
}

} // namespace

QString langCode(const QString &line, bool *raw, bool *block)
{
    QString out = line;
    langBlank(&out, raw, block);
    return out;
}

bool langWordEdge(const QString &code, int at, int end, bool (*word)(QChar))
{
    const bool left = at == 0 || !word(code.at(at - 1));
    const bool right = end >= code.size() || !word(code.at(end));
    return left && right;
}
