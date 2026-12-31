// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

bool fitsAt(const QString &code, int at, const QString &name)
{
    return at >= 0 && at + name.size() <= code.size() && code.mid(at, name.size()) == name;
}

bool bareAt(const QString &code, int at, const QString &name)
{
    if (!fitsAt(code, at, name) || (at > 0 && cppWord(code.at(at - 1))))
        return false;
    const int after = at + name.size();
    return after >= code.size() || !cppWord(code.at(after));
}

bool memberAt(const QString &code, int at)
{
    if (at > 0 && (code.at(at - 1) == QLatin1Char('.') || code.at(at - 1) == QLatin1Char('>')))
        return true;
    return at > 1 && code.at(at - 1) == QLatin1Char(':') && code.at(at - 2) == QLatin1Char(':');
}

bool declStop(QChar end)
{
    return end == QLatin1Char('=') || end == QLatin1Char(';') || end == QLatin1Char(',') || end == QLatin1Char('[')
        || end == QLatin1Char('{') || end == QLatin1Char(')');
}

void stepScope(QChar ch, int *depth, QList<CppBind> *scopes)
{
    if (ch == QLatin1Char('{')) {
        ++*depth;
        if (scopes->size() <= *depth)
            scopes->resize(*depth + 1);
        return;
    }
    if (ch != QLatin1Char('}'))
        return;
    *depth = qMax(0, *depth - 1);
    scopes->resize(*depth + 1);
}

int noteLocal(const QString &code, int i, int at, int depth, const QString &name, QList<CppBind> *scopes)
{
    if (!cppDeclAt(code, i, name))
        return 1;
    if (scopes->size() <= depth)
        scopes->resize(depth + 1);
    (*scopes)[depth].line = at;
    (*scopes)[depth].start = i;
    return name.size();
}

void scanLine(const QString &code, int at, int line, int column, int *depth, const QString &name, QList<CppBind> *scopes)
{
    for (int i = 0; i < code.size();) {
        if (at == line && i > column)
            return;
        const QChar ch = code.at(i);
        if (ch == QLatin1Char('{') || ch == QLatin1Char('}')) {
            stepScope(ch, depth, scopes);
            ++i;
            continue;
        }
        i += noteLocal(code, i, at, *depth, name, scopes);
    }
}

bool onName(const CppBind &found, int line, int column, const QString &name)
{
    return found.line == line && column >= found.start && column < found.start + name.size();
}

CppBind newest(const QList<CppBind> &scopes)
{
    for (int d = scopes.size() - 1; d >= 0; --d) {
        if (scopes.at(d).line > 0)
            return scopes.at(d);
    }
    return {};
}

} // namespace

bool cppDeclAt(const QString &code, int at, const QString &name)
{
    if (!bareAt(code, at, name) || memberAt(code, at))
        return false;
    int next = at + name.size();
    while (next < code.size() && code.at(next).isSpace())
        ++next;
    const QChar end = next < code.size() ? code.at(next) : QLatin1Char(';');
    return declStop(end) && !cppTypeBefore(code, at).isEmpty();
}

CppBind cppLocal(const QStringList &lines, const CppFunc &fn, int line, int column, const QString &name, bool *onDecl)
{
    QList<CppBind> scopes;
    scopes.append(CppBind{});
    int depth = 0;
    // fn.from is real code -- the walk that bounded it never runs inside a
    // comment -- so the block state can start closed there.
    bool block = false;
    for (int at = fn.from; at <= qMin(line, fn.to) && at >= 1; ++at)
        scanLine(cppCode(lines.at(at - 1), &block), at, line, column, &depth, name, &scopes);
    const CppBind found = newest(scopes);
    if (onDecl)
        *onDecl = onName(found, line, column, name);
    return found;
}
