// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

int wordStart(const QString &text, int column)
{
    int at = column;
    while (at > 0 && rustWord(text.at(at - 1)))
        --at;
    return at;
}

int wordStop(const QString &text, int column)
{
    int end = column + 1;
    while (end < text.size() && rustWord(text.at(end)))
        ++end;
    return end;
}

bool namedAt(const QString &code, int column, const QString &name, int *at)
{
    QString word;
    *at = rustWordAt(code, column, &word);
    return *at >= 0 && word == name;
}

int skipTurbo(const QString &code, int next)
{
    next = rustSkip(code, next);
    if (!rustScope(code, next))
        return next;
    next = rustSkip(code, next + 2);
    if (next < code.size() && code.at(next) == QLatin1Char('<'))
        return rustPair(code, next, QLatin1Char('<'), QLatin1Char('>'));
    return next;
}

} // namespace

int rustWordAt(const QString &text, int column, QString *word)
{
    if (column < 0 || column >= text.size() || !rustWord(text.at(column)))
        return -1;
    const int at = wordStart(text, column);
    *word = text.mid(at, wordStop(text, column) - at);
    return at;
}

bool rustCall(const QString &code, int column, const QString &name)
{
    int at = 0;
    if (!namedAt(code, column, name, &at))
        return false;
    const int next = rustSkip(code, skipTurbo(code, at + name.size()));
    return next < code.size() && code.at(next) == QLatin1Char('(');
}

bool rustMacro(const QString &code, int column, const QString &name)
{
    int at = 0;
    if (!namedAt(code, column, name, &at))
        return false;
    const int next = rustSkip(code, at + name.size());
    return next < code.size() && code.at(next) == QLatin1Char('!');
}

bool rustDotted(const QString &code, int column, const QString &name)
{
    int at = 0;
    if (!namedAt(code, column, name, &at) || at < 1)
        return false;
    if (code.at(at - 1) == QLatin1Char('.'))
        return true;
    return at >= 2 && rustScope(code, at - 2);
}
