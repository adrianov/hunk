// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GoNav.hpp"

#include <QLatin1String>
#include <QChar>

namespace {

// The identifier after `at`, spaces skipped.
QString goAfter(const QString &code, int at)
{
    return goIdentAt(code, goSkip(code, at));
}

// A name after `at` that is not reserved.
QString goFreshName(const QString &code, int at)
{
    const QString name = goAfter(code, at);
    return !name.isEmpty() && !goReserved(name) ? name : QString();
}

// The end of the last plain ident strictly inside the parens that open at
// `open`, with the close paren index out.
void goRecvScan(const QString &code, int open, int *end, int *close)
{
    int depth = 0;
    for (int at = open; at < code.size(); ++at) {
        const QChar ch = code.at(at);
        if (ch == QLatin1Char('('))
            ++depth;
        else if (ch == QLatin1Char(')')) {
            if (--depth == 0) {
                *close = at;
                return;
            }
        } else if (depth > 0 && goWord(ch))
            *end = at + goIdentAt(code, at).size();
    }
}

// The word a `(r *Recv)` or `(r Recv)` receiver names: the last plain ident
// inside the parens that open at `at`, with the close paren index out.
QString goRecvOwner(const QString &code, int open, int *close)
{
    int end = -1;
    goRecvScan(code, open, &end, close);
    if (end < 0)
        return {};
    int start = end;
    while (start > open && goWord(code.at(start - 1)))
        --start;
    return code.mid(start, end - start);
}

// The name a `func (r Recv) Name` head declares; the receiver names the owner.
QString goRecvFuncName(const QString &code, int wordEnd, char *kind, QString *owner)
{
    int close = -1;
    const QString own = goRecvOwner(code, wordEnd, &close);
    if (own.isEmpty())
        return {};
    const QString name = goFreshName(code, close + 1);
    if (name.isEmpty())
        return {};
    if (kind)
        *kind = 'f';
    *owner = own;
    return name;
}

// The name a `func Name` head declares.
QString goPlainFuncName(const QString &code, int wordEnd, char *kind)
{
    const QString name = goFreshName(code, wordEnd);
    if (name.isEmpty())
        return {};
    if (kind)
        *kind = 'f';
    return name;
}

// The func a `func Name(...)` or `func (r Recv) Name(...)` line declares.
QString goFuncName(const QString &code, int wordEnd, char *kind, QString *owner)
{
    const int at = goSkip(code, wordEnd);
    if (at >= code.size())
        return {};
    if (code.at(at) == QLatin1Char('('))
        return goRecvFuncName(code, at, kind, owner);
    return goPlainFuncName(code, wordEnd, kind);
}

// The frame a `type` body opens: struct and interface hold members.
char goTypeKind(const QString &tail)
{
    return tail == QLatin1String("struct") || tail == QLatin1String("interface") ? 't' : 'a';
}

// The type a `type Name struct`, `type Name interface`, or alias line
// declares; `type (` opens a group and names nothing.
QString goTypeName(const QString &code, int wordEnd, char *kind)
{
    const int at = goSkip(code, wordEnd);
    if (at < code.size() && code.at(at) == QLatin1Char('(')) {
        if (kind)
            *kind = 'g';
        return {};
    }
    const QString name = goIdentAt(code, at);
    if (name.isEmpty() || goReserved(name))
        return {};
    if (kind)
        *kind = goTypeKind(goAfter(code, at + name.size()));
    return name;
}

// A `var` or `const` line: `var (` or `const (` opens a group and names
// nothing, a single `var Name ...` or `const Name ...` declares a var.
QString goVarName(const QString &code, int wordEnd, char *kind)
{
    const int at = goSkip(code, wordEnd);
    if (at >= code.size())
        return {};
    if (code.at(at) == QLatin1Char('(')) {
        if (kind)
            *kind = 'g';
        return {};
    }
    const QString name = goIdentAt(code, at);
    if (name.isEmpty() || goReserved(name))
        return {};
    if (kind)
        *kind = 'v';
    return name;
}

// A struct field, an interface method, or a group entry: the ident at the
// line head that the enclosing type or group owns.
QString goBodyName(const QString &code, const LangFrame &top, char *kind, QString *owner)
{
    if (top.kind != 't' && top.kind != 'g')
        return {};
    const QString name = goIdentAt(code, 0);
    if (name.isEmpty() || !goWordEdge(code, 0, name.size()) || goReserved(name))
        return {};
    if (kind)
        *kind = 'v';
    *owner = top.name;
    return name;
}

} // namespace

QString goDeclName(const QString &code, const LangFrame &top, char *kind, QString *owner)
{
    const QString trimmed = code.trimmed();
    const QString word = goIdentAt(trimmed, 0);
    if (word == QLatin1String("func"))
        return goFuncName(trimmed, word.size(), kind, owner);
    if (word == QLatin1String("type"))
        return goTypeName(trimmed, word.size(), kind);
    if (word == QLatin1String("var") || word == QLatin1String("const"))
        return goVarName(trimmed, word.size(), kind);
    return goBodyName(trimmed, top, kind, owner);
}
