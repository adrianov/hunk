// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include "LangTune.hpp"

namespace {

bool keyMark(const QString &text, const QString &name)
{
    const QString token = name + QLatin1Char(':');
    int from = 0;
    while ((from = text.indexOf(token, from)) >= 0) {
        const int end = from + token.size();
        const bool left = from == 0 || !rubyWordChar(text.at(from - 1));
        if (left && (end >= text.size() || text.at(end) != QLatin1Char(':')))
            return true;
        from = end;
    }
    return false;
}

bool ownsEnum(const QString &root, const QString &model, const QString &name)
{
    for (const LangDef &def : langHits(root, name, Lang::Ruby)) {
        if (rubyOwns(def.owner, model) && keyMark(def.signature, name))
            return true;
    }
    return false;
}

QString oneHost(const QString &root, const QString &name, const QStringList &hosts)
{
    QString found;
    for (const QString &host : hosts) {
        if (!ownsEnum(root, host, name))
            continue;
        if (!found.isEmpty())
            return {};
        found = host;
    }
    return found;
}

QString enumModel(const QString &root, const QString &name, const QString &type, bool module)
{
    langEnsure(root, name);
    if (!module)
        return ownsEnum(root, type, name) ? type : QString();
    return oneHost(root, name, rubyHosts(type));
}

int matchParen(const QString &text, int close)
{
    int depth = 0;
    for (int at = close; at >= 0; --at) {
        const QChar ch = text.at(at);
        if (ch == QLatin1Char(')'))
            ++depth;
        else if (ch == QLatin1Char('(') && --depth == 0)
            return at;
    }
    return -1;
}

int parenEnd(const QString &text, int at)
{
    if (at <= 0 || text.at(at - 1) != QLatin1Char(')'))
        return at;
    const int open = matchParen(text, at - 1);
    return open < 0 ? 0 : open;
}

int callEnd(const QString &text, int at)
{
    while (at > 0 && QStringLiteral(" \t&").contains(text.at(at - 1)))
        --at;
    at = parenEnd(text, at);
    while (at > 0 && text.at(at - 1).isSpace())
        --at;
    return at;
}

QString callWord(const QString &text, int *at)
{
    const int end = *at;
    while (*at > 0 && rubyWordChar(text.at(*at - 1)))
        --*at;
    return text.mid(*at, end - *at);
}

bool bareQuery(const QString &root, const QString &text, int dot)
{
    for (int at = dot; at > 0;) {
        at = callEnd(text, at);
        const QString word = callWord(text, &at);
        if (!rubyKeeps(root, word))
            return false;
        if (at == 0 || text.at(at - 1) != QLatin1Char('.'))
            return true;
        --at;
    }
    return false;
}

int nameDot(const QString &text, int column, const QString &name)
{
    int at = qBound(0, column, text.size());
    while (at > 0 && rubyWordChar(text.at(at - 1)))
        --at;
    if (at < 1 || text.mid(at, name.size()) != name || text.at(at - 1) != QLatin1Char('.'))
        return -1;
    return at - 1;
}

QString enclose(const QStringList &lines, int line, bool *module)
{
    if (line < 1 || line > lines.size())
        return {};
    const int limit = rubyIndent(lines.at(line - 1));
    for (int at = line - 1; at >= 1; --at) {
        const QString text = lines.at(at - 1);
        if (rubyIndent(text) >= limit)
            continue;
        QString name;
        if (!rubyTypeName(text, &name))
            continue;
        *module = text.trimmed().startsWith(QLatin1String("module "));
        return name;
    }
    return {};
}

} // namespace

// where(...).finished inside an included module opens that enum value on the including class.
QString rubyEnumHost(const LangSpot &spot, const QString &line)
{
    if (spot.line <= 0 || spot.name.isEmpty())
        return {};
    const QString text = line.isEmpty() ? lineAt(spot.root, spot.path, spot.line) : line;
    const int dot = nameDot(text, spot.column, spot.name);
    if (dot < 0 || !bareQuery(spot.root, text, dot))
        return {};
    bool module = false;
    const QString type = enclose(readLines(spot.root, spot.path), spot.line, &module);
    return type.isEmpty() ? QString() : enumModel(spot.root, spot.name, type, module);
}
