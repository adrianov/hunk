// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "JsNav.hpp"

namespace {

bool jsModifier(const QString &word)
{
    return word == QLatin1String("static") || word == QLatin1String("async") || word == QLatin1String("get")
        || word == QLatin1String("set");
}

// A shorthand declaration may start with modifiers: static, async, get, set, or a star.
int modifierEnd(const QString &code, int at)
{
    while (true) {
        while (at < code.size() && code.at(at).isSpace())
            ++at;
        // A star is a modifier too: `*gen(t) {` names gen, not nothing.
        if (at < code.size() && code.at(at) == QLatin1Char('*')) {
            ++at;
            continue;
        }
        const QString word = jsIdentAt(code, at);
        if (word.isEmpty() || !jsModifier(word))
            return at;
        at += word.size();
    }
}

// The name after the modifiers, and the index just past it.
QString shortIdent(const QString &code, int *next)
{
    const int at = modifierEnd(code, 0);
    const QString name = jsIdentAt(code, at);
    int end = at + name.size();
    while (end < code.size() && code.at(end).isSpace())
        ++end;
    *next = end;
    return name;
}

// An object key: the name is followed by its value colon.
QString shortKey(const QString &code, const LangFrame &top, int next, const QString &name, char *kind)
{
    const bool key = next >= code.size() || code.at(next) == QLatin1Char(':');
    if (top.kind != 'o' || !key)
        return {};
    if (kind)
        *kind = 'y';
    return name;
}

// A class field assigns a value; an object key names one.
QString shortValue(const QString &code, const LangFrame &top, int next, const QString &name, char *kind)
{
    if (next < code.size() && code.at(next) == QLatin1Char('=')) {
        if (top.kind != 'c')
            return {};
        if (kind)
            *kind = 'y';
        return name;
    }
    return shortKey(code, top, next, name, kind);
}

} // namespace

// A shorthand method or property inside a class or object body.
QString jsShortName(const QString &code, const LangFrame &top, char *kind)
{
    if (top.kind != 'c' && top.kind != 'o')
        return {};
    int next = 0;
    const QString name = shortIdent(code, &next);
    if (name.isEmpty() || jsReserved(name))
        return {};
    if (next < code.size() && code.at(next) == QLatin1Char('(')) {
        if (kind)
            *kind = 'm';
        return name;
    }
    return shortValue(code, top, next, name, kind);
}

namespace {

// A key's colon only names a key before its value, never inside a ?: arm.
bool jsTernaryStop(QChar ch)
{
    return ch == QLatin1Char(',') || ch == QLatin1Char(';') || ch == QLatin1Char('=') || ch == QLatin1Char('{')
        || ch == QLatin1Char('(') || ch == QLatin1Char(':');
}

// True when the key at `at` sits in the true-or-false arm of a ?: on the line.
bool jsAfterTernary(const QString &code, int at)
{
    for (int back = at - 1; back >= 0; --back) {
        if (code.at(back) == QLatin1Char('?'))
            return true;
        if (jsTernaryStop(code.at(back)))
            return false;
    }
    return false;
}

bool jsKeyAt(const QString &code, int at, int end, const QString &name)
{
    return !name.isEmpty() && !jsReserved(name) && !jsAfterTernary(code, at) && end < code.size()
        && code.at(end) == QLatin1Char(':');
}

bool jsPropKey(const QString &code, int at, const QString &name)
{
    int end = at + name.size();
    while (end < code.size() && code.at(end).isSpace())
        ++end;
    return jsKeyAt(code, at, end, name);
}

} // namespace

// Every object-literal key on the line: ident followed by a colon.
QStringList jsPropKeys(const QString &code)
{
    QStringList keys;
    for (int at = 0; at < code.size(); ++at) {
        if (!jsWord(code.at(at)))
            continue;
        const QString name = jsIdentAt(code, at);
        if (jsPropKey(code, at, name))
            keys.append(name);
        at += qMax(name.size() - 1, 0);
    }
    return keys;
}
