// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// Method parameter line for a bare local of that name.

#include "RubyDetail.hpp"

namespace {

int afterDefName(const QString &line)
{
    QString method;
    if (!rubyDefName(line, &method))
        return -1;
    const int at = line.indexOf(method, line.indexOf(QLatin1String("def")));
    return at < 0 ? -1 : at + method.size();
}

int paramOpen(const QString &sig, int at)
{
    at = rubySkip(sig, at);
    return at < sig.size() && sig.at(at) == QLatin1Char('(') ? at + 1 : at;
}

int paramClose(const QString &sig, int open)
{
    if (sig.lastIndexOf(QLatin1Char('('), open) < 0) {
        const int endless = sig.indexOf(QLatin1String(" ="), open);
        return endless < 0 ? sig.size() : endless;
    }
    int depth = 1;
    for (int at = open; at < sig.size(); ++at) {
        if (sig.at(at) == QLatin1Char('('))
            ++depth;
        else if (sig.at(at) == QLatin1Char(')') && --depth == 0)
            return at;
    }
    return sig.size();
}

bool paramLead(const QString &sig, int at, int open)
{
    at = at > open ? at - 1 : -1;
    while (at >= open && sig.at(at).isSpace())
        --at;
    if (at < open)
        return true;
    const QChar ch = sig.at(at);
    return ch == QLatin1Char('(') || ch == QLatin1Char(',') || ch == QLatin1Char('*') || ch == QLatin1Char('&');
}

bool paramTail(const QString &sig, int at, int close)
{
    at = rubySkip(sig, at);
    if (at >= close)
        return true;
    const QChar ch = sig.at(at);
    return ch == QLatin1Char(',') || ch == QLatin1Char(')') || ch == QLatin1Char(':') || ch == QLatin1Char('=');
}

int lineAtOffset(const QStringList &lines, int first, int last, int offset)
{
    for (int line = first; line <= last; ++line) {
        const int n = lines.at(line - 1).size();
        if (offset <= n)
            return line;
        offset -= n + 1;
    }
    return last;
}

bool paramHit(const QString &sig, int at, int open, int close, const QString &name)
{
    return rubyWordHit(sig, at, name) && paramLead(sig, at, open) && paramTail(sig, at + name.size(), close);
}

} // namespace

int rubyParamAt(const QStringList &lines, int defLine, const QString &name)
{
    const int last = rubySigEnd(lines, defLine);
    const QString sig = rubyJoin(lines, defLine, last);
    const int named = afterDefName(lines.at(defLine - 1));
    if (named < 0)
        return 0;
    const int open = paramOpen(sig, named);
    const int close = paramClose(sig, open);
    for (int at = sig.indexOf(name, open); at >= 0 && at < close; at = sig.indexOf(name, at + 1)) {
        if (paramHit(sig, at, open, close, name))
            return lineAtOffset(lines, defLine, last, at);
    }
    return 0;
}
