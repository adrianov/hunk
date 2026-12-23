// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

bool rustWord(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

bool rustListed(const char *const *words, const QString &word)
{
    for (; *words; ++words) {
        if (word == QLatin1String(*words))
            return true;
    }
    return false;
}

QString rustComment(const QStringList &lines, int line)
{
    QStringList notes;
    for (int at = line - 1; at >= 1; --at) {
        const QString trimmed = lines.at(at - 1).trimmed();
        if (trimmed.isEmpty() && notes.isEmpty())
            continue;
        if (trimmed.isEmpty() || !trimmed.startsWith(QLatin1String("//")))
            break;
        notes.prepend(lines.at(at - 1));
    }
    return notes.join(QLatin1Char('\n'));
}

int rustSkip(const QString &code, int at)
{
    while (at < code.size() && code.at(at).isSpace())
        ++at;
    return at;
}

int rustPair(const QString &code, int at, QChar open, QChar close)
{
    int nest = 0;
    for (; at < code.size(); ++at) {
        if (code.at(at) == open)
            ++nest;
        else if (code.at(at) == close && --nest == 0)
            return at + 1;
    }
    return at;
}

namespace {

int skipAttr(const QString &code, int at)
{
    ++at;
    if (at < code.size() && code.at(at) == QLatin1Char('!'))
        ++at;
    at = rustSkip(code, at);
    if (at >= code.size() || code.at(at) != QLatin1Char('['))
        return at;
    return rustSkip(code, rustPair(code, at, QLatin1Char('['), QLatin1Char(']')));
}

} // namespace

int rustAttr(const QString &code, int at)
{
    at = rustSkip(code, at);
    while (at < code.size() && code.at(at) == QLatin1Char('#'))
        at = skipAttr(code, at);
    return at;
}

QString rustIdent(const QString &code, int *at)
{
    *at = rustSkip(code, *at);
    if (*at >= code.size() || !(code.at(*at).isLetter() || code.at(*at) == QLatin1Char('_')))
        return {};
    const int start = *at;
    while (*at < code.size() && rustWord(code.at(*at)))
        ++*at;
    return code.mid(start, *at - start);
}

bool rustScope(const QString &code, int at)
{
    return at >= 0 && at + 1 < code.size() && code.at(at) == QLatin1Char(':') && code.at(at + 1) == QLatin1Char(':');
}

void rustNoteBind(QList<RustBind> *binds, int line, int start)
{
    binds->append(RustBind{line, start});
}

bool rustKw(const QString &code, int *at, const char *word)
{
    const int start = rustSkip(code, *at);
    const QLatin1String key(word);
    if (start + key.size() > code.size() || code.mid(start, key.size()) != key)
        return false;
    const int end = start + key.size();
    if (end < code.size() && rustWord(code.at(end)))
        return false;
    *at = end;
    return true;
}

int rustNest(const QString &code, int nest)
{
    for (const QChar ch : code) {
        if (ch == QLatin1Char('(') || ch == QLatin1Char('[') || ch == QLatin1Char('{'))
            ++nest;
        else if (ch == QLatin1Char(')') || ch == QLatin1Char(']') || ch == QLatin1Char('}'))
            --nest;
    }
    return nest;
}
