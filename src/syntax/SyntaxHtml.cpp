// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

int htmlTagEnd(const QString &text, int index)
{
    const int gt = text.indexOf(QLatin1Char('>'), index + 1);
    return gt < 0 ? text.size() : gt + 1;
}

// The tag name starts past </, <!, and <?; <?xml declarations parse like tags with attributes.
int nameStart(const QString &text, int index, int stop)
{
    int cursor = index + 1;
    if (cursor < stop
        && (text.at(cursor) == QLatin1Char('/') || text.at(cursor) == QLatin1Char('!')
            || text.at(cursor) == QLatin1Char('?')))
        ++cursor;
    return cursor;
}

bool nameChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('-') || ch == QLatin1Char('_')
        || ch == QLatin1Char(':') || ch == QLatin1Char('.');
}

int nameEnd(const QString &text, int at)
{
    int cursor = at;
    while (cursor < text.size() && nameChar(text.at(cursor)))
        ++cursor;
    return cursor;
}

// Attribute coloring stops at the Ruby chunk inside an .erb tag: <div class="<%= x %>".
int attrStop(const QString &text, int index, int gt)
{
    const int erb = text.indexOf(QLatin1String("<%"), index + 1);
    return erb >= 0 && erb < gt ? erb : gt;
}

// A tag needs a letter name after </, <!, or <?: <div, <?xml; a lone "<" stays plain text.
int tagName(const QString &text, int index, int gt)
{
    const int start = nameStart(text, index, gt);
    if (start >= gt || !text.at(start).isLetter())
        return -1;
    const int name = nameEnd(text, start);
    return name > start ? name : -1;
}

// The tag closed on this line: color the '>' and start an embedded script or style body.
int finishTag(const QString &text, int index, int gt, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if (text.at(gt - 1) != QLatin1Char('>'))
        return gt;
    addSpan(out, gt - 1, gt, SynKind::Keyword);
    scan->embed = embedOpen(text, index, gt);
    return scan->embed == Lang::None ? gt : embedBody(text, gt, rule, scan, out);
}

} // namespace

// A tag colors its name and brackets as keywords. Attribute names and values color in
// SyntaxAttr.cpp; &amp;-style entities color in SyntaxEntity.cpp. A lone "<" that starts no
// name stays plain text.
int eatTag(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if ((rule.flags & Html) == 0 || text.at(index) != QLatin1Char('<'))
        return index;
    const int gt = htmlTagEnd(text, index);
    const int name = tagName(text, index, gt);
    if (name < 0)
        return index;
    addSpan(out, index, name, SynKind::Keyword);
    const int stop = attrStop(text, index, gt);
    colorAttrs(text, name, stop, out);
    if (stop != gt)
        return stop;
    return finishTag(text, index, gt, rule, scan, out);
}
