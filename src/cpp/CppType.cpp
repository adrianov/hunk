// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

bool usingAlias(const QString &trimmed, const QStringList &words, QString *name, char *kind)
{
    if (words.size() < 2 || words.at(1) == QLatin1String("namespace"))
        return false;
    const int at = trimmed.indexOf(words.at(1));
    const QString rest = at < 0 ? QString() : trimmed.mid(at + words.at(1).size()).trimmed();
    if (!rest.startsWith(QLatin1Char('=')))
        return false;
    *name = words.at(1);
    *kind = 'u';
    return true;
}

bool enumName(const QStringList &words, QString *name, char *kind)
{
    int at = 1;
    if (words.size() > 1 && (words.at(1) == QLatin1String("class") || words.at(1) == QLatin1String("struct")))
        ++at;
    if (at >= words.size() || cppListed(cppStmt(), words.at(at)))
        return false;
    *name = words.at(at);
    *kind = 'e';
    return true;
}

bool className(const QStringList &words, QString *name, char *kind)
{
    if (words.size() < 2 || cppListed(cppStmt(), words.at(1)))
        return false;
    *name = words.at(1);
    *kind = 'c';
    return true;
}

bool angleChar(QChar ch, int *angle)
{
    if (ch == QLatin1Char('<')) {
        ++*angle;
        return true;
    }
    if (ch == QLatin1Char('>') && *angle > 0) {
        --*angle;
        return true;
    }
    return false;
}

bool parenChar(QChar ch, int *paren)
{
    if (ch == QLatin1Char('(')) {
        ++*paren;
        return true;
    }
    if (ch == QLatin1Char(')') && *paren > 0) {
        --*paren;
        return true;
    }
    return false;
}

int depthChar(QChar ch, int *angle, int *paren)
{
    if (angleChar(ch, angle) || parenChar(ch, paren) || *angle > 0 || *paren > 0)
        return 0;
    if (ch == QLatin1Char(';'))
        return -1;
    return ch == QLatin1Char('{') ? 1 : 0;
}

bool recordKind(const QString &word)
{
    return word == QLatin1String("class") || word == QLatin1String("struct") || word == QLatin1String("union");
}

} // namespace

bool cppTypeDecl(const QString &code, QString *name, char *kind)
{
    const QString trimmed = code.trimmed();
    const QStringList words = cppWords(trimmed, 0, trimmed.size());
    if (words.isEmpty())
        return false;
    if (words.at(0) == QLatin1String("using"))
        return usingAlias(trimmed, words, name, kind);
    if (words.at(0) == QLatin1String("enum"))
        return enumName(words, name, kind);
    if (recordKind(words.at(0)))
        return className(words, name, kind);
    return false;
}

// 1 when the text opens, -1 when it terminates, 0 to keep looking.
int opensMark(const QString &code, int *angle, int *paren)
{
    for (int i = 0; i < code.size(); ++i) {
        const int mark = depthChar(code.at(i), angle, paren);
        if (mark != 0)
            return mark;
    }
    return 0;
}

// Whether the type or namespace opens within the look-ahead window. `code`
// is the declaration line already blanked by the caller; the block state
// copy advances over the window without reaching the walk.
bool cppOpens(const QStringList &lines, int line, const QString &code, bool block)
{
    int angle = 0;
    int paren = 0;
    int mark = opensMark(code, &angle, &paren);
    if (mark != 0)
        return mark > 0;
    for (int at = line + 1; at <= lines.size() && at < line + 8; ++at) {
        mark = opensMark(cppCode(lines.at(at - 1), &block), &angle, &paren);
        if (mark != 0)
            return mark > 0;
    }
    return false;
}
