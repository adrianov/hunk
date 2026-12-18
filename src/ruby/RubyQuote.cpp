// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool nameEdge(const QString &text, int at)
{
    const int end = at + 10;
    const bool left = at == 0 || !rubyWordChar(text.at(at - 1));
    return left && (end >= text.size() || !rubyWordChar(text.at(end)));
}

bool scopeColon(const QString &text, int at)
{
    return at + 1 < text.size() && text.at(at + 1) == QLatin1Char(':');
}

int quoteAt(const QString &text, int key)
{
    const int at = rubySkip(text, key + 10);
    if (at >= text.size() || text.at(at) != QLatin1Char(':') || scopeColon(text, at))
        return -1;
    return rubySkip(text, at + 1);
}

QString constBody(QString body)
{
    while (body.startsWith(QLatin1String("::")))
        body.remove(0, 2);
    if (body.isEmpty() || !body.at(0).isUpper())
        return {};
    const QString name = rubyConst(body, 0, rubyWordEnd(body, 0));
    return name == body ? name : QString();
}

bool covers(int column, int at, int end)
{
    return end >= 0 && column >= at && column <= end;
}

QString quotedConst(const QString &text, int at, int column)
{
    if (at < 0 || at >= text.size())
        return {};
    const QChar ch = text.at(at);
    if (ch != QLatin1Char('\'') && ch != QLatin1Char('"'))
        return {};
    const int end = text.indexOf(ch, at + 1);
    return covers(column, at, end) ? constBody(text.mid(at + 1, end - at - 1)) : QString();
}

QString quoteKey(const QString &text, int key, int column)
{
    if (!nameEdge(text, key))
        return {};
    return quotedConst(text, quoteAt(text, key), column);
}

bool assocWord(const QString &word)
{
    return word == QLatin1String("belongs_to") || word == QLatin1String("has_many") || word == QLatin1String("has_one");
}

int assocNext(const QString &text)
{
    QString word;
    int next = 0;
    if (!rubyWord(text, rubySkip(text, 0), &word, &next) || !assocWord(word))
        return -1;
    return next;
}

int symbolAt(const QString &text, int next)
{
    next = rubySkip(text, next);
    if (next < text.size() && text.at(next) == QLatin1Char('('))
        next = rubySkip(text, next + 1);
    if (next >= text.size() || text.at(next) != QLatin1Char(':') || scopeColon(text, next))
        return -1;
    return next;
}

bool symbolCovers(const QString &text, int at, int column, const QString &name)
{
    const int end = at + 1 + name.size();
    if (name.isEmpty() || column < at || column >= end || text.mid(at + 1, name.size()) != name)
        return false;
    return end >= text.size() || !rubyWordChar(text.at(end));
}

} // namespace

// belongs_to :user under the column opens User.
QString rubyAssocClass(const QString &text, int column, const QString &name, const QString &signature)
{
    const int next = assocNext(text);
    if (next < 0)
        return {};
    const int at = symbolAt(text, next);
    if (at < 0 || !symbolCovers(text, at, column, name))
        return {};
    return constBody(rubyAssocType(signature.isEmpty() ? text : signature, name));
}

// class_name: 'User' under the column opens that class.
QString rubyClassQuote(const QString &text, int column)
{
    if (column < 0)
        return {};
    for (int from = 0; from < text.size();) {
        const int key = text.indexOf(QLatin1String("class_name"), from);
        if (key < 0)
            return {};
        from = key + 10;
        const QString name = quoteKey(text, key, column);
        if (!name.isEmpty())
            return name;
    }
    return {};
}
