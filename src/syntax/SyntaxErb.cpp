// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

Rule rubyRule()
{
    return ruleFor(Lang::Ruby);
}

int erbOpen(const QString &text, int index)
{
    if (!QStringView(text).sliced(index).startsWith(u"<%"))
        return 0;
    int n = 2;
    if (index + n >= text.size())
        return n;
    const QChar mark = text.at(index + n);
    if (mark == QLatin1Char('=') || mark == QLatin1Char('#') || mark == QLatin1Char('-'))
        ++n;
    return n;
}

int erbClose(const QString &text, int from)
{
    const int at = text.indexOf(QLatin1String("%>"), from);
    if (at < 0)
        return -1;
    return at > from && text.at(at - 1) == QLatin1Char('-') ? at - 1 : at;
}

int closeWidth(const QString &text, int at)
{
    return text.at(at) == QLatin1Char('-') ? 3 : 2;
}

bool erbComment(const QString &text, int index, int open)
{
    return open >= 3 && text.at(index + 2) == QLatin1Char('#');
}

void erbSpan(const QString &text, int from, int to, bool comment, QList<SynSpan> *out)
{
    if (comment)
        addSpan(out, from, to, SynKind::Comment);
    else
        colorRuby(text, from, to, out);
}

int openErb(const QString &text, int openAt, int open, bool comment, Scan *scan, QList<SynSpan> *out)
{
    erbSpan(text, openAt + open, text.size(), comment, out);
    scan->code = true;
    scan->remark = comment;
    return text.size();
}

int closeErb(const QString &text, int openAt, int open, bool comment, Scan *scan, QList<SynSpan> *out)
{
    const int close = erbClose(text, openAt + open);
    if (close < 0)
        return openErb(text, openAt, open, comment, scan, out);
    erbSpan(text, openAt + open, close, comment, out);
    const int width = closeWidth(text, close);
    addSpan(out, close, close + width, SynKind::Keyword);
    return close + width;
}

void resumeBody(const QString &text, int from, int to, const Scan *scan, QList<SynSpan> *out)
{
    erbSpan(text, from, to, scan->remark, out);
}

} // namespace

void colorRuby(const QString &text, int start, int end, QList<SynSpan> *out)
{
    if (end <= start)
        return;
    const Rule rule = rubyRule();
    Scan scan;
    QList<SynSpan> local;
    const QString slice = text.mid(start, end - start);
    for (int index = 0; index < slice.size();) {
        const int next = takeToken(slice, index, rule, &scan, &local);
        index = next == index ? index + 1 : next;
    }
    for (const SynSpan &span : local)
        addSpan(out, span.start + start, span.end + start, span.kind);
}

int eatErb(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if ((rule.flags & Erb) == 0)
        return index;
    const int open = erbOpen(text, index);
    if (open == 0)
        return index;
    addSpan(out, index, index + open, SynKind::Keyword);
    return closeErb(text, index, open, erbComment(text, index, open), scan, out);
}

int resumeErb(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    Q_UNUSED(rule);
    const int close = erbClose(text, 0);
    if (close < 0) {
        resumeBody(text, 0, text.size(), scan, out);
        return text.size();
    }
    const int width = closeWidth(text, close);
    resumeBody(text, 0, close, scan, out);
    addSpan(out, close, close + width, SynKind::Keyword);
    scan->code = false;
    scan->remark = false;
    return close + width;
}
