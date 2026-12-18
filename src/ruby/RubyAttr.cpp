// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool readerWord(const QString &word)
{
    return word == QLatin1String("attr_reader") || word == QLatin1String("attr_accessor");
}

QString symbolAt(const QString &line, int at, int stop, int *end)
{
    *end = at + 1;
    if (at + 1 >= stop || line.at(at) != QLatin1Char(':') || line.at(at + 1) == QLatin1Char(':'))
        return {};
    QString found;
    return rubyWord(line, at + 1, &found, end) ? found : QString();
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

bool readerLine(const QString &line, int *next)
{
    QString word;
    return rubyWord(line, rubySkip(line, 0), &word, next) && readerWord(word);
}

} // namespace

QStringList rubyAttrList(const QString &line)
{
    QStringList names;
    int next = 0;
    if (!readerLine(line, &next))
        return names;
    const int hash = line.indexOf(QLatin1Char('#'));
    const int stop = hash < 0 ? line.size() : hash;
    for (int at = next; at < stop; ++at) {
        int end = at;
        const QString found = symbolAt(line, at, stop, &end);
        if (found.isEmpty())
            continue;
        names.append(found);
        at = end - 1;
    }
    return names;
}

bool rubyNoteAttrs(const QStringList &lines, int line, const QString &path, const QString &text, const QString &owner,
                   bool method, QHash<QString, QList<LangDef>> *out)
{
    if (owner.isEmpty() || method)
        return false;
    const QStringList names = rubyAttrList(text);
    if (names.isEmpty())
        return false;
    LangDef def = rubyAt(lines, line, path);
    def.owner = owner;
    def.body.clear();
    for (const QString &name : names)
        (*out)[name].push_back(def);
    return true;
}

bool rubyAttrSig(const QString &signature)
{
    int next = 0;
    return readerLine(signature.section(QLatin1Char('\n'), 0, 0), &next);
}

bool rubyAttrReader(const QString &line, const QString &name)
{
    return !name.isEmpty() && rubyAttrList(line).contains(name);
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
