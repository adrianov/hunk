// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

int defAt(const QStringList &lines, int line)
{
    int limit = rubyIndent(lines.at(line - 1));
    for (int at = line; at >= 1; --at) {
        const QString text = lines.at(at - 1);
        if (text.isEmpty() || rubyIndent(text) > limit)
            continue;
        limit = rubyIndent(text);
        QString name;
        if (rubyDefName(text, &name))
            return at;
        if (rubyTypeName(text, &name))
            return 0;
    }
    return 0;
}

int methodEnd(const QStringList &lines, int defLine)
{
    if (rubyClosed(lines.at(defLine - 1)))
        return defLine;
    const int indent = rubyIndent(lines.at(defLine - 1));
    for (int at = defLine + 1; at <= lines.size(); ++at) {
        if (rubyIndent(lines.at(at - 1)) <= indent && rubyEndLine(lines.at(at - 1)))
            return at;
    }
    return lines.size();
}

int blockEnd(const QStringList &lines, int open, int last)
{
    const int indent = rubyIndent(lines.at(open - 1));
    for (int at = open + 1; at <= last; ++at) {
        const QString text = lines.at(at - 1);
        if (text.isEmpty() || rubyIndent(text) > indent)
            continue;
        return rubyEndLine(text) ? at : open;
    }
    return open;
}

// Nearest assignment at or above the hover, the method parameter, or the block parameter that covers that line.
int localAt(const QStringList &lines, int defLine, int hover, const QString &name)
{
    const int last = methodEnd(lines, defLine);
    int assign = rubyParamAt(lines, defLine, name);
    for (int at = defLine; at <= last; ++at) {
        const QString text = lines.at(at - 1);
        if (rubyAssigned(text, name) && at <= hover)
            assign = at;
        if (rubyBlockArg(text, name) && hover >= at && hover <= blockEnd(lines, at, last))
            return at;
    }
    return assign;
}

LangDef localDef(const QStringList &lines, int line, const QString &path)
{
    LangDef def = rubyAt(lines, line, path);
    if (!rubyAssignOpen(def.signature))
        def.body.clear();
    return def;
}

enum class Token { Miss, Call, Bare };

bool called(const QString &line, int at, int end)
{
    if (at > 0 && line.at(at - 1) == QLatin1Char('.'))
        return true;
    const int next = rubySkip(line, end);
    return next < line.size() && line.at(next) == QLatin1Char('(');
}

Token tokenAt(const QString &line, int column, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return Token::Miss;
        const int end = at + name.size();
        if (rubyWordHit(line, at, name) && column >= at && column < end)
            return called(line, at, end) ? Token::Call : Token::Bare;
        from = end;
    }
    return Token::Miss;
}

int localLine(const LangSpot &spot)
{
    if (spot.line < 1 || spot.name.isEmpty() || spot.name.at(0).isUpper() || spot.name.startsWith(QLatin1Char('@')))
        return 0;
    const QStringList lines = linesFor(spot.root, spot.path);
    if (spot.line > lines.size() || tokenAt(lines.at(spot.line - 1), spot.column, spot.name) != Token::Bare)
        return 0;
    const int defLine = defAt(lines, spot.line);
    return defLine > 0 ? localAt(lines, defLine, spot.line, spot.name) : 0;
}

} // namespace

int rubyLocalLine(const LangSpot &spot)
{
    return localLine(spot);
}

int rubyLocalBind(const LangSpot &spot)
{
    const int at = localLine(spot);
    return at == spot.line ? at : 0;
}

int rubyMethodLastAt(const LangSpot &spot)
{
    const QStringList lines = linesFor(spot.root, spot.path);
    if (spot.line < 1 || spot.line > lines.size())
        return 0;
    const int opened = defAt(lines, spot.line);
    return opened > 0 ? methodEnd(lines, opened) : 0;
}

bool rubyExtra(const LangSpot &spot, LangDef *out)
{
    const int at = localLine(spot);
    if (at > 0) {
        if (at == spot.line) {
            *out = {};
            return true;
        }
        *out = localDef(linesFor(spot.root, spot.path), at, spot.path);
        return true;
    }
    if (spot.name == QLatin1String("super")) {
        *out = rubySuper(spot);
        return true;
    }
    const LangDef column = schemaFind(spot.root, spot.receiver, spot.name, spot.path, spot.line);
    if (!column.found() || (column.path == spot.path && column.line == spot.line))
        return false;
    *out = column;
    return true;
}

QString rubySeek(const QString &root, const QString &path, int line, const QString &name)
{
    if (name == QLatin1String("super"))
        return rubyMethodAt(root, path, line);
    return name;
}
