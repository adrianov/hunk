// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "JsNav.hpp"

namespace {

QString nameAfter(const QString &code, int at, const QString &word)
{
    int next = at + word.size();
    // The `(` of an anonymous function is not a name gap: `function (event) {`
    // names nothing, and `event` is its parameter, never a definition.
    while (next < code.size() && !jsWord(code.at(next)) && code.at(next) != QLatin1Char('('))
        ++next;
    return jsIdentAt(code, next);
}

QString headName(const QString &code, int at, const QString &word)
{
    const QString name = nameAfter(code, at, word);
    return !name.isEmpty() && !jsReserved(name) ? name : QString();
}

char headKind(const QString &word)
{
    if (word == QLatin1String("function"))
        return 'f';
    if (word == QLatin1String("class"))
        return 't';
    if (word == QLatin1String("const") || word == QLatin1String("let") || word == QLatin1String("var"))
        return 'p';
    return 0;
}

// A const, let, or var declares only with an initializer on the line.
bool jsDeclared(const QString &code, int at, const QString &word, const QString &name)
{
    const int nameAt = code.indexOf(name, at + word.size());
    return nameAt >= 0 && code.indexOf(QLatin1Char('='), nameAt + name.size()) >= 0;
}

// The name and frame kind a head keyword declares at `at`; empty when it declares nothing.
QString headDecl(const QString &code, int at, const QString &word, char *kind)
{
    const char head = headKind(word);
    if (head == 0)
        return {};
    const QString name = headName(code, at, word);
    if (name.isEmpty() || (head == 'p' && !jsDeclared(code, at, word, name)))
        return {};
    if (kind)
        *kind = head;
    return name;
}

} // namespace

QString jsDeclName(const QString &code, const LangFrame &top, char *kind)
{
    for (int at = 0; at < code.size(); ++at) {
        if (!jsWord(code.at(at)))
            continue;
        const QString word = jsIdentAt(code, at);
        const QString name = headDecl(code, at, word, kind);
        if (!name.isEmpty())
            return name;
        at += qMax(word.size() - 1, 0);
    }
    return jsShortName(code, top, kind);
}
