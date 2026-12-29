// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool callChar(QChar ch)
{
    return rubyWordChar(ch) || ch == QLatin1Char('?') || ch == QLatin1Char('!');
}

bool stuck(const QString &line, int at, int end)
{
    if (at > 0 && callChar(line.at(at - 1)))
        return true;
    return end < line.size() && callChar(line.at(end));
}

// `&:name` covering the cursor, as in map(&:number).
int procAt(const QString &line, int column, const QString &name)
{
    const QString mark = QLatin1String("&:") + name;
    const int at = line.lastIndexOf(mark, qMax(0, column));
    const int end = at + mark.size();
    if (at < 0 || column >= end || stuck(line, at, end))
        return -1;
    return at;
}

// Start of map in map(&:name) or map &:name. -1 when there is no call word.
int callStart(const QString &line, int amp)
{
    int at = amp;
    while (at > 0 && QStringLiteral(" \t(").contains(line.at(at - 1)))
        --at;
    const int word = at;
    while (at > 0 && callChar(line.at(at - 1)))
        --at;
    return at < word ? at : -1;
}

// Index just before `.map` or `&.map`. -1 when the call has no receiver.
int dotEnd(const QString &line, int call)
{
    if (call <= 0 || line.at(call - 1) != QLatin1Char('.'))
        return -1;
    return call > 1 && line.at(call - 2) == QLatin1Char('&') ? call - 2 : call - 1;
}

QString exprOwner(const LangSpot &spot, const QString &expr)
{
    const QString typed = rubyOwnedExpr(spot, expr);
    return typed.isEmpty() ? rubyNameType(spot, expr.trimmed()) : typed;
}

} // namespace

// map(&:name) opens name on the model the receiver relation returns.
QString rubyProcType(const LangSpot &spot, const QString &line)
{
    if (spot.column < 0 || spot.name.isEmpty())
        return {};
    const QString text = line.isEmpty() ? lineAt(spot.root, spot.path, spot.line, spot.old) : line;
    const int amp = procAt(text, spot.column, spot.name);
    const int call = amp < 0 ? -1 : callStart(text, amp);
    const int end = call < 0 ? -1 : dotEnd(text, call);
    return end < 0 ? QString() : exprOwner(spot, text.left(end));
}
