// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

// Position after "<<", and after "~" or "-" when present. -1 when this is not a heredoc opener.
int skipHereHead(const QString &text, int index, HereDoc *doc)
{
    if (!QStringView(text).sliced(index).startsWith(QLatin1String("<<")))
        return -1;
    int at = index + 2;
    if (at < text.size() && (text.at(at) == QLatin1Char('~') || text.at(at) == QLatin1Char('-'))) {
        doc->indent = true;
        ++at;
    }
    return at;
}

int tagEnd(const QString &text, int at)
{
    while (at < text.size() && (text.at(at).isLetterOrNumber() || text.at(at) == QLatin1Char('_')))
        ++at;
    return at;
}

bool quoteClosed(const QString &text, int at, QChar quote)
{
    return quote.isNull() || (at < text.size() && text.at(at) == quote);
}

int readHereTag(const QString &text, int at, QChar quote, HereDoc *doc)
{
    if (at >= text.size() || (!text.at(at).isLetter() && text.at(at) != QLatin1Char('_')))
        return -1;
    const int end = tagEnd(text, at);
    if (!quoteClosed(text, end, quote))
        return -1;
    doc->tag = text.mid(at, end - at);
    doc->interp = quote != QLatin1Char('\'');
    return quote.isNull() ? end : end + 1;
}

// After "<<", optional "~" or "-", optional quotes, then the tag. Returns index on failure.
int hereOpen(const QString &text, int index, HereDoc *doc)
{
    int at = skipHereHead(text, index, doc);
    if (at < 0)
        return index;
    QChar quote;
    if (at < text.size() && (text.at(at) == QLatin1Char('\'') || text.at(at) == QLatin1Char('"')))
        quote = text.at(at++);
    const int end = readHereTag(text, at, quote, doc);
    return end < 0 ? index : end;
}

bool hereClose(const QString &text, const HereDoc &doc)
{
    int at = 0;
    if (doc.indent) {
        while (at < text.size() && text.at(at).isSpace())
            ++at;
    }
    if (!QStringView(text).sliced(at).startsWith(doc.tag))
        return false;
    return QStringView(text).sliced(at + doc.tag.size()).trimmed().isEmpty();
}

// Next "#{" in a heredoc line, skipping a backslash pair. End of line when none remain.
int herePart(const QString &text, int cursor)
{
    for (; cursor < text.size(); ++cursor) {
        if (text.at(cursor) == QLatin1Char('\\'))
            ++cursor;
        else if (QStringView(text).sliced(cursor).startsWith(u"#{"))
            break;
    }
    return qMin(cursor, int(text.size()));
}

// Color interpolation from index at `depth`, and keep that depth on the open heredoc.
int openCode(const QString &text, int index, int depth, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    const int close = codeEnd(text, index, rule, scan, out, &depth);
    scan->heredocs.first().depth = depth;
    return close;
}

// Color a heredoc body from piece, with content scanned from `from`, as a string with "#{code}".
int hereRest(const QString &text, int piece, int from, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    const int cursor = herePart(text, from);
    if (cursor >= text.size() || !QStringView(text).sliced(cursor).startsWith(u"#{")) {
        addSpan(out, piece, text.size(), SynKind::String);
        return text.size();
    }
    addSpan(out, piece, cursor + 2, SynKind::String);
    const int close = openCode(text, cursor + 2, 0, rule, scan, out);
    if (close >= text.size())
        return close;
    return hereRest(text, close, close + 1, rule, scan, out);
}

} // namespace

// Ruby <<~TAG, <<-TAG, <<TAG, and quoted tags. The body starts on the next line.
int eatHere(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if ((rule.flags & RubyId) == 0 || text.at(index) != QLatin1Char('<'))
        return index;
    HereDoc doc;
    const int end = hereOpen(text, index, &doc);
    if (end == index)
        return index;
    scan->heredocs.append(doc);
    addSpan(out, index, end, SynKind::String);
    return end;
}

// A heredoc body line is a string, and "#{...}" is code unless the tag was single-quoted.
int resumeHere(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    const HereDoc doc = scan->heredocs.constFirst();
    if (doc.depth >= 0) {
        const int close = openCode(text, 0, doc.depth, rule, scan, out);
        return close >= text.size() ? close : hereRest(text, close, close + 1, rule, scan, out);
    }
    if (hereClose(text, doc)) {
        addSpan(out, 0, text.size(), SynKind::String);
        scan->heredocs.removeFirst();
        return text.size();
    }
    if (!doc.interp) {
        addSpan(out, 0, text.size(), SynKind::String);
        return text.size();
    }
    return hereRest(text, 0, 0, rule, scan, out);
}
