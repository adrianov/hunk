// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

int skipAngles(const QString &code, int at)
{
    at = rustSkip(code, at);
    if (at < code.size() && code.at(at) == QLatin1Char('<'))
        return rustPair(code, at, QLatin1Char('<'), QLatin1Char('>'));
    return at;
}

QString typeName(const QString &code, int at)
{
    at = skipAngles(code, at);
    QString last;
    while (true) {
        const QString word = rustIdent(code, &at);
        if (word.isEmpty() || word == QLatin1String("for"))
            break;
        last = word;
        at = skipAngles(code, at);
        if (!rustScope(code, at))
            break;
        at += 2;
    }
    return last;
}

int forAt(const QString &code, int at)
{
    for (; at < code.size(); ++at) {
        int next = at;
        if (rustKw(code, &next, "for"))
            return next;
        if (code.at(at) == QLatin1Char('{'))
            return -1;
    }
    return -1;
}

} // namespace

QString rustImplOwner(const QString &code)
{
    int at = rustItemAt(code);
    rustKw(code, &at, "unsafe");
    if (!rustKw(code, &at, "impl"))
        return {};
    const int split = forAt(code, at);
    return typeName(code, split < 0 ? at : split);
}
