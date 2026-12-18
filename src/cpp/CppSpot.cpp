// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

#include "RubyDetail.hpp"

namespace {

bool pairAt(const QString &code, int at, QChar right, QChar left)
{
    return at > 1 && code.at(at - 1) == right && code.at(at - 2) == left;
}

bool beforeDot(const QString &code, int at)
{
    if (at > 0 && code.at(at - 1) == QLatin1Char('.'))
        return true;
    return pairAt(code, at, QLatin1Char('>'), QLatin1Char('-')) || pairAt(code, at, QLatin1Char(':'), QLatin1Char(':'));
}

bool namedAt(const QString &code, int column, const QString &name, int *at)
{
    QString word;
    *at = cppWordAt(code, column, &word);
    return *at >= 0 && word == name;
}

QString recvWord(const QStringList &lines, const LangSpot &spot)
{
    if (spot.receiver.at(0).isUpper() || spot.receiver.contains(QLatin1String("::")))
        return spot.receiver;
    const CppFunc fn = cppFuncAt(cppFuncs(lines), spot.line);
    if (fn.from <= 0 || spot.line < 1 || spot.line > lines.size())
        return {};
    const CppBind bind = cppLocal(lines, fn, spot.line, spot.column, spot.receiver, nullptr);
    if (bind.line <= 0)
        return {};
    return cppTypeBefore(cppCode(lines.at(bind.line - 1)), bind.start);
}

bool skipped(const QStringList &lines, const LangSpot &spot)
{
    const QString code = cppCode(lines.at(spot.line - 1));
    return cppCall(code, spot.column, spot.name) || cppDotted(code, spot.column, spot.name);
}

} // namespace

int wordEnd(const QString &text, int column)
{
    int end = column + 1;
    while (end < text.size() && cppWord(text.at(end)))
        ++end;
    return end;
}

int cppWordAt(const QString &text, int column, QString *word)
{
    if (column < 0 || column >= text.size() || !cppWord(text.at(column)))
        return -1;
    int at = column;
    while (at > 0 && cppWord(text.at(at - 1)))
        --at;
    *word = text.mid(at, wordEnd(text, column) - at);
    return at;
}

bool cppCall(const QString &code, int column, const QString &name)
{
    int at = 0;
    if (!namedAt(code, column, name, &at))
        return false;
    int next = at + name.size();
    while (next < code.size() && code.at(next).isSpace())
        ++next;
    return next < code.size() && code.at(next) == QLatin1Char('(');
}

bool cppDotted(const QString &code, int column, const QString &name)
{
    int at = 0;
    if (!namedAt(code, column, name, &at))
        return false;
    return beforeDot(code, at);
}

QString cppRecv(const QStringList &lines, const LangSpot &spot)
{
    if (spot.receiver == QLatin1String("this"))
        return cppFuncAt(cppFuncs(lines), spot.line).owner;
    if (spot.receiver.isEmpty())
        return {};
    return recvWord(lines, spot);
}

bool fillLocal(const QStringList &lines, const LangSpot &spot, LangDef *out)
{
    const CppFunc fn = cppFuncAt(cppFuncs(lines), spot.line);
    if (fn.from <= 0)
        return false;
    bool onDecl = false;
    const CppBind bind = cppLocal(lines, fn, spot.line, spot.column, spot.name, &onDecl);
    if (bind.line <= 0)
        return false;
    if (onDecl)
        return true;
    out->path = spot.path;
    out->line = bind.line;
    out->signature = lines.at(bind.line - 1).trimmed();
    return true;
}

bool cppExtra(const LangSpot &spot, LangDef *out)
{
    if (spot.name.isEmpty() || spot.name.at(0).isUpper() || spot.line < 1)
        return false;
    const QStringList lines = linesFor(spot.root, spot.path);
    if (spot.line > lines.size() || skipped(lines, spot))
        return false;
    return fillLocal(lines, spot, out);
}
