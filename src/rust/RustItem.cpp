// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

const char *kSkip[] = {"const", "async", "unsafe", "default", "extern", "move", "mut", "ref", "dyn", "impl", nullptr};

void visAt(const QString &code, int *at)
{
    if (!rustKw(code, at, "pub"))
        return;
    *at = rustSkip(code, *at);
    if (*at < code.size() && code.at(*at) == QLatin1Char('('))
        *at = rustPair(code, *at, QLatin1Char('('), QLatin1Char(')'));
}

int itemAt(const QString &code)
{
    int at = rustAttr(code, 0);
    visAt(code, &at);
    return rustSkip(code, at);
}

bool kindKw(const QString &code, int *at, const char *word, char kind, RustItem *item)
{
    if (!rustKw(code, at, word))
        return false;
    item->kind = kind;
    item->name = rustIdent(code, at);
    return !item->name.isEmpty();
}

bool constItem(const QString &code, int *at, RustItem *item)
{
    if (rustKw(code, at, "const")) {
        int next = *at;
        if (rustKw(code, &next, "fn") || rustKw(code, &next, "async") || rustKw(code, &next, "unsafe"))
            return false;
        item->kind = 'c';
        item->name = rustIdent(code, at);
        return !item->name.isEmpty();
    }
    if (!rustKw(code, at, "static"))
        return false;
    rustKw(code, at, "mut");
    item->kind = 'c';
    item->name = rustIdent(code, at);
    return !item->name.isEmpty();
}

void skipExtern(const QString &code, int *at)
{
    *at = rustSkip(code, *at);
    if (*at >= code.size() || code.at(*at) != QLatin1Char('"'))
        return;
    ++*at;
    while (*at < code.size() && code.at(*at) != QLatin1Char('"'))
        ++*at;
    if (*at < code.size())
        ++*at;
}

bool fnItem(const QString &code, int at, RustItem *item)
{
    while (true) {
        int next = at;
        const QString word = rustIdent(code, &next);
        if (word.isEmpty() || !rustListed(kSkip, word))
            break;
        at = next;
        if (word == QLatin1String("extern"))
            skipExtern(code, &at);
    }
    if (!rustKw(code, &at, "fn"))
        return false;
    item->kind = 'f';
    item->name = rustIdent(code, &at);
    return !item->name.isEmpty();
}

bool macroItem(const QString &code, int *at, RustItem *item)
{
    if (!rustKw(code, at, "macro_rules"))
        return false;
    *at = rustSkip(code, *at);
    if (*at >= code.size() || code.at(*at) != QLatin1Char('!'))
        return false;
    ++*at;
    item->kind = 'a';
    item->name = rustIdent(code, at);
    return !item->name.isEmpty();
}

} // namespace

bool rustItem(const QString &code, RustItem *item)
{
    *item = {};
    int at = itemAt(code);
    if (at >= code.size())
        return false;
    if (constItem(code, &at, item) || macroItem(code, &at, item))
        return true;
    if (kindKw(code, &at, "struct", 's', item) || kindKw(code, &at, "enum", 'e', item)
        || kindKw(code, &at, "union", 's', item) || kindKw(code, &at, "trait", 'r', item)
        || kindKw(code, &at, "type", 'y', item) || kindKw(code, &at, "mod", 'm', item))
        return true;
    return fnItem(code, at, item);
}

bool rustField(const QString &code, QString *name)
{
    int at = itemAt(code);
    const QString word = rustIdent(code, &at);
    at = rustSkip(code, at);
    if (word.isEmpty() || at >= code.size() || code.at(at) != QLatin1Char(':'))
        return false;
    if (at + 1 < code.size() && code.at(at + 1) == QLatin1Char(':'))
        return false;
    *name = word;
    return true;
}

bool rustVariant(const QString &code, QString *name)
{
    int at = itemAt(code);
    const QString word = rustIdent(code, &at);
    if (word.isEmpty() || rustListed(kSkip, word) || word.at(0).isLower())
        return false;
    *name = word;
    return true;
}

bool rustDone(char kind, const QString &code, int nest)
{
    if (kind != 'c' && kind != 'y' && code.contains(QLatin1Char('{')))
        return true;
    return nest <= 0 && code.contains(QLatin1Char(';'));
}

int rustItemAt(const QString &code)
{
    return itemAt(code);
}
