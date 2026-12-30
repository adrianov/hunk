// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

int skipQuote(const QString &line, int at)
{
    const QChar quote = line.at(at);
    for (++at; at < line.size(); ++at) {
        if (line.at(at) == QLatin1Char('\\'))
            ++at;
        else if (line.at(at) == quote)
            return at + 1;
    }
    return line.size();
}

bool hashComment(const QString &line, int at)
{
    return line.at(at) == QLatin1Char('#') && (at + 1 >= line.size() || line.at(at + 1) != QLatin1Char('{'));
}

bool keyColon(const QString &text, int at)
{
    const int colon = rubySkip(text, at);
    return colon < text.size() && text.at(colon) == QLatin1Char(':')
        && (colon + 1 >= text.size() || text.at(colon + 1) != QLatin1Char(':'));
}

bool rocketAt(const QString &text, int at)
{
    const int mark = rubySkip(text, at);
    return mark + 1 < text.size() && text.at(mark) == QLatin1Char('=') && text.at(mark + 1) == QLatin1Char('>');
}

bool rocketKey(const QString &text, int at)
{
    return at + 1 < text.size() && text.at(at) == QLatin1Char(':') && text.at(at + 1).isLetter();
}

int takeKey(const QString &text, int at, int depth, int line, QList<RubyHashKey> *keys)
{
    const bool rocket = rocketKey(text, at);
    QString word;
    int next = 0;
    if (!rubyWord(text, rocket ? at + 1 : at, &word, &next))
        return 0;
    if (depth == 1 && (rocket ? rocketAt(text, next) : keyColon(text, next)))
        keys->append(RubyHashKey{word, line, text});
    return next;
}

void takeBrace(QChar ch, int *depth)
{
    if (ch == QLatin1Char('{'))
        ++*depth;
    else if (ch == QLatin1Char('}') && *depth > 0)
        --*depth;
}

void takeLine(const QString &text, int line, int *depth, QList<RubyHashKey> *keys)
{
    for (int at = 0; at < text.size();) {
        if (hashComment(text, at))
            return;
        if (text.at(at) == QLatin1Char('"') || text.at(at) == QLatin1Char('\'')) {
            at = skipQuote(text, at);
            continue;
        }
        const int next = takeKey(text, at, *depth, line, keys);
        if (next > 0) {
            at = next;
            continue;
        }
        takeBrace(text.at(at), depth);
        ++at;
    }
}

int valueAt(const QString &text, bool assign)
{
    const int eq = assign ? text.indexOf(QLatin1Char('=')) : -1;
    return eq >= 0 ? rubySkip(text, eq + 1) : rubySkip(text, 0);
}

} // namespace

bool rubyHashValue(const QStringList &lines, int line)
{
    const int last = rubySigEnd(lines, line);
    for (int at = line; at <= last; ++at) {
        const QString text = lines.at(at - 1);
        const int from = valueAt(text, at == line);
        if (from < text.size() && text.at(from) == QLatin1Char('{'))
            return true;
        if (from < text.size() && !hashComment(text, from))
            return false;
    }
    return false;
}

QList<RubyHashKey> rubyHashKeys(const QStringList &lines, int line)
{
    QList<RubyHashKey> keys;
    if (!rubyHashValue(lines, line))
        return keys;
    int depth = 0;
    for (int at = line; at <= rubySigEnd(lines, line); ++at)
        takeLine(lines.at(at - 1), at, &depth, &keys);
    return keys;
}
