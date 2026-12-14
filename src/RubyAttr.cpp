// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool readerWord(const QString &word)
{
    return word == QLatin1String("attr_reader") || word == QLatin1String("attr_accessor");
}

bool symbolNamed(const QString &line, int at, int stop, const QString &name)
{
    if (at + 1 >= stop || line.at(at) != QLatin1Char(':') || line.at(at + 1) == QLatin1Char(':'))
        return false;
    QString found;
    int end = 0;
    return rubyWord(line, at + 1, &found, &end) && found == name;
}

bool afterAssign(const QString &text, int end)
{
    int at = end;
    while (at < text.size() && text.at(at).isSpace())
        ++at;
    if (at >= text.size() || text.at(at) != QLatin1Char('='))
        return false;
    return at + 1 >= text.size() || !QStringLiteral("=>~").contains(text.at(at + 1));
}

bool ivarWrite(const QString &text, int at, int end)
{
    if ((at > 0 && text.at(at - 1) == QLatin1Char('@')) || (end < text.size() && rubyWordChar(text.at(end))))
        return false;
    return afterAssign(text, end);
}

} // namespace

bool rubyAttrReader(const QString &line, const QString &name)
{
    int next = 0;
    QString word;
    if (!rubyWord(line, rubySkip(line, 0), &word, &next) || !readerWord(word))
        return false;
    const int hash = line.indexOf(QLatin1Char('#'));
    const int stop = hash < 0 ? line.size() : hash;
    for (int at = next; at < stop; ++at) {
        if (symbolNamed(line, at, stop, name))
            return true;
    }
    return false;
}

bool rubyIvarAssigned(const QString &line, const QString &name)
{
    const QString ivar = QLatin1Char('@') + name;
    const int hash = line.indexOf(QLatin1Char('#'));
    const QString text = hash < 0 ? line : line.left(hash);
    int from = 0;
    while (from < text.size()) {
        const int at = text.indexOf(ivar, from);
        if (at < 0)
            return false;
        const int end = at + ivar.size();
        from = qMax(end, at + 1);
        if (ivarWrite(text, at, end))
            return true;
    }
    return false;
}
