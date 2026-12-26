// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

const char *kKind[] = {
    "class", "struct", "enum", "union", "using", "namespace", "typedef", "template", "public", "private", "protected",
    "signals", "slots", nullptr};

bool varLead(const QString &trimmed)
{
    if (!cppLead(trimmed))
        return false;
    const QString first = cppWords(trimmed, 0, trimmed.size()).value(0);
    return !cppListed(cppStmt(), first) && !cppListed(kKind, first);
}

bool declEnd(QChar end)
{
    return end == QLatin1Char('=') || end == QLatin1Char(';') || end == QLatin1Char(',') || end == QLatin1Char('[')
        || end == QLatin1Char('{');
}

QChar stopChar(const QString &code, int end)
{
    int next = end;
    while (next < code.size() && code.at(next).isSpace())
        ++next;
    return next < code.size() ? code.at(next) : QLatin1Char(';');
}

bool varWord(const QString &code, int start, int end, QString *name, int *at)
{
    const QString word = code.mid(start, end - start);
    if (!declEnd(stopChar(code, end)) || cppListed(cppStmt(), word) || cppListed(cppSpec(), word))
        return false;
    if (!cppTyped(code.left(start)))
        return false;
    *name = word;
    if (at)
        *at = start;
    return true;
}

QString bareDecl(QString code)
{
    int angle = 0;
    for (int i = 0; i < code.size(); ++i) {
        const QChar ch = code.at(i);
        if (ch == QLatin1Char('<'))
            ++angle;
        else if (ch == QLatin1Char('>') && angle > 0)
            --angle;
        else if (angle > 0)
            code[i] = QLatin1Char(' ');
    }
    return code;
}

} // namespace

bool cppVarDecl(const QString &code, QString *name, int *at)
{
    if (!varLead(code.trimmed()))
        return false;
    const QString bare = bareDecl(code);
    for (int i = 0; i < bare.size();) {
        if (!cppWord(bare.at(i))) {
            ++i;
            continue;
        }
        const int start = i;
        while (i < bare.size() && cppWord(bare.at(i)))
            ++i;
        if (varWord(bare, start, i, name, at))
            return true;
    }
    return false;
}

bool cppNamespace(const QString &code)
{
    const QString trimmed = code.trimmed();
    return trimmed.startsWith(QLatin1String("namespace ")) || trimmed.startsWith(QLatin1String("namespace{"))
        || trimmed == QLatin1String("namespace");
}
