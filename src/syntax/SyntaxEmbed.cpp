// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

// <script / <style with the name ending at whitespace or the tag end, so <scripts> stays a plain tag.
bool tagIs(const QString &inner, const QLatin1String word)
{
    const int size = word.size();
    return inner.size() >= size && inner.startsWith(word, Qt::CaseInsensitive)
        && (inner.size() == size || inner.at(size).isSpace());
}

Lang embedLang(const QString &inner)
{
    if (tagIs(inner, QLatin1String("script")))
        return Lang::Js;
    if (tagIs(inner, QLatin1String("style")))
        return Lang::Css;
    return Lang::None;
}

// </script must end at a tag boundary, so </scripts> stays inside the region.
bool atClose(const QString &text, int at, int size)
{
    return at + size >= text.size() || text.at(at + size).isSpace()
        || text.at(at + size) == QLatin1Char('>') || text.at(at + size) == QLatin1Char('/');
}

// Index of the region's closing tag, or -1 when it stays open past this line.
int closeAt(const QString &text, Lang lang, int from)
{
    const QLatin1String tag = lang == Lang::Js ? QLatin1String("</script") : QLatin1String("</style");
    for (int at = text.indexOf(tag, from, Qt::CaseInsensitive); at >= 0;
         at = text.indexOf(tag, at + 1, Qt::CaseInsensitive)) {
        if (atClose(text, at, tag.size()))
            return at;
    }
    return -1;
}

// Colors [from, limit) with the embedded rule; a JS or CSS /* comment carries over lines via scan.
void colorInner(const QString &text, int from, int limit, const Rule &inner, Scan *scan, QList<SynSpan> *out)
{
    if (limit <= from)
        return;
    QList<SynSpan> local;
    const QString slice = text.mid(from, limit - from);
    for (int index = 0; index < slice.size();) {
        const int next = takeToken(slice, index, inner, scan, &local);
        index = next == index ? index + 1 : next;
    }
    for (const SynSpan &span : local)
        addSpan(out, span.start + from, span.end + from, span.kind);
}

// Where the embedded coloring stops: the next Ruby chunk in an .erb file, or the line limit.
int erbChunk(const QString &text, int index, int limit, bool erb)
{
    if (!erb)
        return limit;
    const int at = text.indexOf(QLatin1String("<%"), index);
    return at >= 0 && at < limit ? at : limit;
}

// Colors the region text up to limit; returns the index it reached, which lands past limit
// when a Ruby chunk swallows the closing tag.
int embedInner(const QString &text, int from, int limit, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    const Rule inner = ruleFor(scan->embed);
    const bool erb = (rule.flags & Erb) != 0;
    int index = from;
    while (index < limit) {
        const int chunk = erbChunk(text, index, limit, erb);
        colorInner(text, index, chunk, inner, scan, out);
        if (chunk > index) {
            index = chunk;
            continue;
        }
        index = eatErb(text, index, rule, scan, out);
    }
    return index;
}

// The region ends: its closing tag colors like any other tag, and the inner language's
// cross-line state dies with it.
int closeEmbed(const QString &text, int close, Scan *scan, QList<SynSpan> *out)
{
    const int end = htmlTagEnd(text, close);
    addSpan(out, close, end, SynKind::Keyword);
    scan->embed = Lang::None;
    scan->block = false;
    scan->triple = false;
    scan->quote = 0;
    return end;
}

} // namespace

// Colors the region up to this line's closing tag, or the whole line when it stays open.
int embedBody(const QString &text, int from, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    const int close = closeAt(text, scan->embed, from);
    const int index = embedInner(text, from, close < 0 ? text.size() : close, rule, scan, out);
    if (close < 0 || index > close)
        return text.size();
    return closeEmbed(text, close, scan, out);
}

Lang embedOpen(const QString &text, int index, int end)
{
    if (text.at(end - 1) != QLatin1Char('>') || text.at(end - 2) == QLatin1Char('/'))
        return Lang::None;
    return embedLang(text.mid(index + 1, end - index - 2));
}

// Colors a line that continues an open <script> or <style> region: an inner string or block
// comment carries over, like it does outside the region.
int resumeEmbed(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    const Rule inner = ruleFor(scan->embed);
    int index = 0;
    if (scan->triple)
        index = resumeString(text, scan, out);
    if (scan->block)
        index = resumeBlock(text, inner, scan, out);
    if (scan->code)
        index = resumeErb(text, rule, scan, out);
    return embedBody(text, index, rule, scan, out);
}
