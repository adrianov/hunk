// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// The name a Python line declares: def and async def, class, and the simple
// assignments and annotations that sit at the head of a line.

#include "PyNav.hpp"

namespace {

QString identAt(const QString &code, int at)
{
    int end = at;
    while (end < code.size() && pyWord(code.at(end)))
        ++end;
    return code.mid(at, end - at);
}

// The first word character at or after `at`, or -1.
int wordAt(const QString &code, int at)
{
    while (at < code.size() && !pyWord(code.at(at)))
        ++at;
    return at < code.size() ? at : -1;
}

// The name that follows the keyword at `at`, e.g. the def after "async".
QString nameAfter(const QString &code, int at, const QString &word)
{
    const int next = wordAt(code, at + word.size());
    return next < 0 ? QString() : identAt(code, next);
}

// The def name an "async def" pair declares, or empty.
QString asyncName(const QString &code, int at, const QString &word, char *mark)
{
    const int defAt = wordAt(code, at + word.size());
    if (defAt < 0 || identAt(code, defAt) != QLatin1String("def"))
        return {};
    if (mark)
        *mark = 'f';
    return nameAfter(code, defAt, QStringLiteral("def"));
}

// The name the keyword at `at` declares, and its frame kind.
QString headName(const QString &code, int at, const QString &word, char *mark)
{
    if (word != QLatin1String("class") && word != QLatin1String("def") && word != QLatin1String("async"))
        return {};
    if (word != QLatin1String("async")) {
        if (mark)
            *mark = word == QLatin1String("class") ? 't' : 'f';
        return nameAfter(code, at, word);
    }
    return asyncName(code, at, word, mark);
}

// The word at the head of the line with the rest after it. The first
// non-space character must be a word, so a dedented `) -> Type:` close is
// never read as an annotation.
QString headOf(const QString &code, int *end)
{
    int at = 0;
    while (at < code.size() && code.at(at).isSpace())
        ++at;
    if (at >= code.size() || !pyWord(code.at(at)))
        return {};
    const QString name = identAt(code, at);
    int after = at + name.size();
    while (after < code.size() && code.at(after).isSpace())
        ++after;
    *end = after;
    return name;
}

} // namespace

QString pyDeclName(const QString &code, char *kind)
{
    for (int at = 0; at < code.size(); ++at) {
        if (!pyWord(code.at(at)))
            continue;
        const QString word = identAt(code, at);
        char mark = 0;
        const QString name = headName(code, at, word, &mark);
        if (!name.isEmpty()) {
            if (kind)
                *kind = mark;
            return name;
        }
        at += qMax(word.size() - 1, 0);
    }
    return {};
}

QString pyAssignName(const QString &code)
{
    int after = 0;
    const QString name = headOf(code, &after);
    if (name.isEmpty() || after >= code.size())
        return {};
    const QChar head = code.at(after);
    if (head == QLatin1Char('=') && (after + 1 >= code.size() || code.at(after + 1) != QLatin1Char('=')))
        return name;
    // `name: Type` declares, with or without an assignment after it.
    return head == QLatin1Char(':') ? name : QString();
}
