// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

void takeName(const QString &code, int at, int line, const QString &name, QList<RustBind> *binds)
{
    rustKw(code, &at, "mut");
    rustKw(code, &at, "ref");
    if (at < code.size() && code.at(at) == QLatin1Char('&'))
        at = rustSkip(code, at + 1);
    rustKw(code, &at, "mut");
    const int start = rustSkip(code, at);
    if (rustIdent(code, &at) == name)
        rustNoteBind(binds, line, start);
}

QString typedName(const QString &code, int at)
{
    at = rustSkip(code, at);
    if (at < code.size() && code.at(at) == QLatin1Char('&'))
        ++at;
    rustKw(code, &at, "mut");
    rustKw(code, &at, "dyn");
    return rustIdent(code, &at);
}

bool pathOrStruct(const QString &code, int at, const QString &word)
{
    if (word.isEmpty())
        return false;
    if (word.at(0).isUpper() || (at < code.size() && code.at(at) == QLatin1Char('{')))
        return true;
    return rustScope(code, at);
}

struct ParamWalk {
    int depth = 0;
    int line = 0;
    int from = 0;
    bool on = false;
};

void startParam(ParamWalk *walk, int at)
{
    walk->on = true;
    walk->depth = 1;
    walk->line = 0;
    walk->from = at;
}

void endParam(ParamWalk *walk, const QStringList &codes, const QString &name, QList<RustBind> *binds, int at)
{
    if (walk->line >= 1 && walk->line <= codes.size())
        takeName(codes.at(walk->line - 1), walk->from, walk->line, name, binds);
    walk->from = at + 1;
    walk->line = 0;
}

void markParam(ParamWalk *walk, int line, int at, QChar ch)
{
    if (walk->line == 0 && !ch.isSpace() && ch != QLatin1Char(',')) {
        walk->line = line;
        walk->from = at;
    }
}

bool closeAngle(const QString &code, int at)
{
    return code.at(at) == QLatin1Char('>') && (at == 0 || code.at(at - 1) != QLatin1Char('-'));
}

void stepDepth(ParamWalk *walk, const QString &code, int at)
{
    const QChar ch = code.at(at);
    if (ch == QLatin1Char('(') || ch == QLatin1Char('<') || ch == QLatin1Char('['))
        ++walk->depth;
    else if (ch == QLatin1Char(')') || ch == QLatin1Char(']') || closeAngle(code, at))
        --walk->depth;
}

void stepParam(ParamWalk *walk, const QStringList &codes, int line, int at, QChar ch, const QString &name,
               QList<RustBind> *binds)
{
    if (!walk->on) {
        if (ch == QLatin1Char('('))
            startParam(walk, at + 1);
        return;
    }
    markParam(walk, line, at, ch);
    stepDepth(walk, codes.at(line - 1), at);
    if ((walk->depth == 1 && ch == QLatin1Char(',')) || walk->depth == 0)
        endParam(walk, codes, name, binds, at);
}

bool findFn(const QString &code, int *at)
{
    while (*at < code.size()) {
        if (rustKw(code, at, "fn"))
            return true;
        ++*at;
    }
    return false;
}

bool paramOpen(const QStringList &codes, const RustFn &fn, int *line, int *at)
{
    bool seen = false;
    for (int n = fn.from; n <= fn.to && n <= codes.size(); ++n) {
        const QString code = codes.at(n - 1);
        int i = n == fn.from ? rustAttr(code, 0) : 0;
        if (!seen) {
            if (!findFn(code, &i))
                continue;
            rustIdent(code, &i);
            seen = true;
        }
        const int open = code.indexOf(QLatin1Char('('), i);
        if (open < 0)
            continue;
        *line = n;
        *at = open;
        return true;
    }
    return false;
}

} // namespace

void rustParams(const QStringList &codes, const RustFn &fn, const QString &name, QList<RustBind> *binds)
{
    int line = 0;
    int at = 0;
    if (!paramOpen(codes, fn, &line, &at))
        return;
    ParamWalk walk;
    for (; line <= fn.to && line <= codes.size(); ++line) {
        const QString code = codes.at(line - 1);
        for (; at < code.size(); ++at) {
            stepParam(&walk, codes, line, at, code.at(at), name, binds);
            if (walk.on && walk.depth == 0)
                return;
        }
        at = 0;
    }
}

QString rustAssigned(const QString &code, int start)
{
    const int eq = code.indexOf(QLatin1Char('='), start);
    if (eq < 0)
        return {};
    int at = eq + 1;
    rustKw(code, &at, "mut");
    const QString word = rustIdent(code, &at);
    return pathOrStruct(code, rustSkip(code, at), word) ? word : QString();
}

QString rustTyped(const QString &code, int at)
{
    return typedName(code, at);
}
