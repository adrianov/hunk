// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

int skipSpace(const QString &code, int i)
{
    while (i > 0 && code.at(i - 1).isSpace())
        --i;
    return i;
}

int skipStars(const QString &code, int i)
{
    i = skipSpace(code, i);
    while (i > 0 && (code.at(i - 1) == QLatin1Char('*') || code.at(i - 1) == QLatin1Char('&')))
        i = skipSpace(code, i - 1);
    return i;
}

int skipAngles(const QString &code, int i)
{
    if (i <= 0 || code.at(i - 1) != QLatin1Char('>'))
        return i;
    int angle = 0;
    for (--i; i >= 0; --i) {
        if (code.at(i) == QLatin1Char('>'))
            ++angle;
        else if (code.at(i) == QLatin1Char('<') && --angle == 0) {
            --i;
            break;
        }
    }
    return skipSpace(code, i + 1);
}

} // namespace

QString cppTypeBefore(const QString &code, int nameAt)
{
    int start = 0;
    const QString word = cppBefore(code, skipAngles(code, skipStars(code, nameAt)), &start);
    if (word != QLatin1String("const") && word != QLatin1String("volatile")) {
        if (cppListed(cppStmt(), word) || cppListed(cppSpec(), word))
            return {};
        return word;
    }
    const QString next = cppBefore(code, start, &start);
    if (cppListed(cppStmt(), next) || cppListed(cppSpec(), next))
        return {};
    return next;
}

QList<CppFunc> cppFuncs(const QStringList &lines)
{
    QList<CppFunc> funcs;
    cppWalk(lines, {}, nullptr, &funcs);
    return funcs;
}

CppFunc cppFuncAt(const QList<CppFunc> &funcs, int line)
{
    CppFunc best;
    int span = -1;
    for (const CppFunc &fn : funcs) {
        if (line < fn.from || line > fn.to)
            continue;
        const int wide = fn.to - fn.from;
        if (span >= 0 && wide >= span)
            continue;
        best = fn;
        span = wide;
    }
    return best;
}
