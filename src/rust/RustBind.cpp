// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

const char *kPat[] = {"mut", "ref", "pub", "in", "if", "while", "let", "for", nullptr};

bool bindWord(const QString &word, const QString &name)
{
    return word == name && !rustListed(kPat, word) && word.at(0).isLower();
}

void patNames(const QString &code, int from, int to, int line, const QString &name, QList<RustBind> *binds)
{
    for (int at = from; at < to && at < code.size();) {
        if (!rustWord(code.at(at))) {
            ++at;
            continue;
        }
        const int start = at;
        while (at < code.size() && rustWord(code.at(at)))
            ++at;
        if (bindWord(code.mid(start, at - start), name))
            rustNoteBind(binds, line, start);
    }
}

int patEnd(const QString &code, int at)
{
    int nest = 0;
    for (; at < code.size(); ++at) {
        nest = rustNest(QString(code.at(at)), nest);
        if (nest > 0)
            continue;
        if (code.at(at) == QLatin1Char('=') || code.at(at) == QLatin1Char(':'))
            return at;
        int next = at;
        if (rustKw(code, &next, "in"))
            return at;
    }
    return at;
}

bool letAt(const QString &code, int *at)
{
    int next = *at;
    if (rustKw(code, &next, "for") || rustKw(code, &next, "let")) {
        *at = next;
        return true;
    }
    if (!rustKw(code, &next, "if") && !rustKw(code, &next, "while"))
        return false;
    if (!rustKw(code, &next, "let"))
        return false;
    *at = next;
    return true;
}

void matchArms(const QString &code, int line, const QString &name, QList<RustBind> *binds)
{
    int from = 0;
    while (from < code.size()) {
        const int at = code.indexOf(QLatin1String("=>"), from);
        if (at < 0)
            return;
        patNames(code, from, at, line, name, binds);
        from = at + 2;
    }
}

void letLine(const QString &code, int line, const QString &name, QList<RustBind> *binds)
{
    for (int at = 0; at < code.size(); ++at) {
        int next = at;
        if (!letAt(code, &next))
            continue;
        patNames(code, next, patEnd(code, next), line, name, binds);
        at = next;
    }
    matchArms(code, line, name, binds);
    const int bar = code.indexOf(QLatin1Char('|'));
    const int end = bar < 0 ? -1 : code.indexOf(QLatin1Char('|'), bar + 1);
    if (end > bar)
        patNames(code, bar + 1, end, line, name, binds);
}

RustBind newest(const QList<RustBind> &binds, int line, int column)
{
    RustBind found;
    for (const RustBind &bind : binds) {
        if (bind.line > line || (bind.line == line && bind.start > column))
            continue;
        found = bind;
    }
    return found;
}

} // namespace

RustBind rustLocal(const QStringList &codes, const RustFn &fn, int line, int column, const QString &name, bool *onDecl)
{
    QList<RustBind> binds;
    if (fn.from <= 0)
        return {};
    rustParams(codes, fn, name, &binds);
    for (int at = fn.from; at <= qMin(line, fn.to) && at <= codes.size(); ++at)
        letLine(codes.at(at - 1), at, name, &binds);
    const RustBind found = newest(binds, line, column);
    if (onDecl)
        *onDecl = found.line == line && column >= found.start && column < found.start + name.size();
    return found;
}

QString rustBindType(const QStringList &codes, const RustBind &bind, const QString &name)
{
    if (bind.line <= 0 || bind.line > codes.size())
        return {};
    const QString code = codes.at(bind.line - 1);
    const int at = rustSkip(code, bind.start + name.size());
    if (at < code.size() && code.at(at) == QLatin1Char(':'))
        return rustTyped(code, at + 1);
    return rustAssigned(code, bind.start);
}
