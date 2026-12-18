// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

const char *kStmt[] = {
    "if", "else", "for", "while", "do", "switch", "case", "return", "goto", "break", "continue", "throw", "try",
    "catch", "sizeof", "new", "delete", "and", "or", "not", "xor", "this", "true", "false", "nullptr",
    "static_assert", "decltype", "co_return", "co_await", "co_yield", "alignas", "alignof", "typeid", "asm",
    nullptr};

const char *kSpec[] = {
    "explicit", "inline", "static", "virtual", "constexpr", "consteval", "constinit", "friend", "extern", "const",
    "volatile", "mutable", "override", "final", "noexcept", nullptr};

const char *kTrail[] = {"const", "override", "final", "noexcept", nullptr};

void blankAt(QString *out, int *i)
{
    const QChar quote = out->at(*i);
    for (++*i; *i < out->size(); ++*i) {
        if (out->at(*i) == QLatin1Char('\\')) {
            if (*i + 1 < out->size())
                (*out)[++*i] = QLatin1Char(' ');
            continue;
        }
        if (out->at(*i) == quote)
            return;
        (*out)[*i] = QLatin1Char(' ');
    }
}

} // namespace

bool cppWord(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

bool cppListed(const char *const *words, const QString &word)
{
    for (; *words; ++words) {
        if (word == QLatin1String(*words))
            return true;
    }
    return false;
}

const char *const *cppStmt()
{
    return kStmt;
}

const char *const *cppSpec()
{
    return kSpec;
}

QString cppBefore(const QString &text, int at, int *start)
{
    while (at > 0 && text.at(at - 1).isSpace())
        --at;
    const int end = at;
    while (at > 0 && cppWord(text.at(at - 1)))
        --at;
    if (start)
        *start = at;
    return text.mid(at, end - at);
}

QStringList cppWords(const QString &text, int from, int to)
{
    QStringList words;
    for (int i = from; i < to && i < text.size();) {
        if (!cppWord(text.at(i))) {
            ++i;
            continue;
        }
        const int start = i;
        while (i < to && i < text.size() && cppWord(text.at(i)))
            ++i;
        words.append(text.mid(start, i - start));
    }
    return words;
}

QString cppCode(const QString &line)
{
    QString out = line;
    for (int i = 0; i < out.size(); ++i) {
        const QChar ch = out.at(i);
        if (ch == QLatin1Char('"') || ch == QLatin1Char('\''))
            blankAt(&out, &i);
    }
    const int slash = out.indexOf(QLatin1String("//"));
    return slash < 0 ? out : out.left(slash);
}

bool cppLead(const QString &trimmed)
{
    if (trimmed.isEmpty())
        return false;
    const QChar ch = trimmed.at(0);
    return ch != QLatin1Char('#') && ch != QLatin1Char(':') && ch != QLatin1Char('}') && ch != QLatin1Char('{');
}

bool cppAllowed(const QString &prefix)
{
    for (const QChar ch : prefix) {
        if (cppWord(ch) || ch.isSpace() || ch == QLatin1Char('*') || ch == QLatin1Char('&') || ch == QLatin1Char(':')
            || ch == QLatin1Char('<') || ch == QLatin1Char('>') || ch == QLatin1Char(','))
            continue;
        return false;
    }
    return true;
}

bool cppTyped(const QString &prefix)
{
    if (!cppAllowed(prefix))
        return false;
    bool typed = false;
    for (const QString &word : cppWords(prefix, 0, prefix.size())) {
        if (cppListed(kStmt, word))
            return false;
        if (!cppListed(kSpec, word))
            typed = true;
    }
    return typed;
}

QString cppComment(const QStringList &lines, int line)
{
    QStringList notes;
    for (int at = line - 1; at >= 1; --at) {
        const QString trimmed = lines.at(at - 1).trimmed();
        if (trimmed.isEmpty()) {
            if (notes.isEmpty())
                continue;
            break;
        }
        if (!trimmed.startsWith(QLatin1String("//")))
            break;
        notes.prepend(lines.at(at - 1));
    }
    return notes.join(QLatin1Char('\n'));
}

int cppParens(const QString &code)
{
    int delta = 0;
    for (const QChar ch : code) {
        if (ch == QLatin1Char('('))
            ++delta;
        else if (ch == QLatin1Char(')'))
            --delta;
    }
    return delta;
}

bool cppTrailer(const QString &trimmed)
{
    if (trimmed.isEmpty())
        return true;
    const QChar ch = trimmed.at(0);
    if (ch == QLatin1Char(':') || ch == QLatin1Char(','))
        return true;
    return cppListed(kTrail, cppWords(trimmed, 0, trimmed.size()).value(0));
}
