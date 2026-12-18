// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

bool angleAt(QChar ch, bool ident, int *angle)
{
    if (ch == QLatin1Char('<') && ident) {
        ++*angle;
        return true;
    }
    if (ch == QLatin1Char('>') && *angle > 0) {
        --*angle;
        return true;
    }
    return false;
}

int declParen(const QString &code)
{
    int angle = 0;
    bool ident = false;
    for (int i = 0; i < code.size(); ++i) {
        if (cppWord(code.at(i))) {
            ident = true;
            continue;
        }
        if (angleAt(code.at(i), ident, &angle)) {
            ident = false;
            continue;
        }
        if (code.at(i) == QLatin1Char('(') && angle == 0)
            return i;
        ident = false;
    }
    return -1;
}

int qualStart(const QString &text, int i)
{
    while (i > 0 && text.at(i - 1).isSpace())
        --i;
    if (i < 2 || text.at(i - 1) != QLatin1Char(':') || text.at(i - 2) != QLatin1Char(':'))
        return -1;
    int start = 0;
    if (cppBefore(text, i - 2, &start).isEmpty())
        return -1;
    return start;
}

int chainAt(const QString &text, int nameAt)
{
    int chain = nameAt;
    int i = nameAt;
    while (i > 0) {
        const int start = qualStart(text, i);
        if (start < 0)
            break;
        chain = start;
        i = start;
    }
    return chain;
}

QString immediateOwner(const QString &text, int nameAt)
{
    int i = nameAt;
    while (i > 0 && text.at(i - 1).isSpace())
        --i;
    if (i < 2 || text.at(i - 1) != QLatin1Char(':') || text.at(i - 2) != QLatin1Char(':'))
        return {};
    return cppBefore(text, i - 2, nullptr);
}

bool funcName(const QString &code, int paren, CppSig *sig)
{
    int nameAt = 0;
    const QString name = cppBefore(code, paren, &nameAt);
    if (name.isEmpty() || cppListed(cppStmt(), name) || name == QLatin1String("operator"))
        return false;
    if (nameAt > 0 && code.at(nameAt - 1) == QLatin1Char('~'))
        return false;
    if (!cppAllowed(code.left(nameAt)))
        return false;
    sig->name = name;
    sig->nameAt = nameAt;
    return true;
}

bool definedFunc(const QString &code, const CppSig &sig)
{
    const int chain = chainAt(code, sig.nameAt);
    bool typed = false;
    bool expl = false;
    for (const QString &word : cppWords(code, 0, chain)) {
        if (cppListed(cppStmt(), word))
            return false;
        if (word == QLatin1String("explicit"))
            expl = true;
        else if (!cppListed(cppSpec(), word))
            typed = true;
    }
    const bool ctor = !sig.owner.isEmpty() && sig.owner == sig.name;
    if (chain == sig.nameAt)
        return typed || expl;
    return typed || ctor || expl;
}

} // namespace

bool cppFuncDecl(const QString &code, CppSig *sig)
{
    if (!cppLead(code.trimmed()))
        return false;
    const int paren = declParen(code);
    if (paren < 0 || !funcName(code, paren, sig))
        return false;
    sig->owner = immediateOwner(code, sig->nameAt);
    return definedFunc(code, *sig);
}
