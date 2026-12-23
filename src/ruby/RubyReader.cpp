// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

int typeAt(const QStringList &lines, int line)
{
    int limit = rubyIndent(lines.at(line - 1));
    for (int at = line; at >= 1; --at) {
        const QString text = lines.at(at - 1);
        if (text.isEmpty() || rubyIndent(text) > limit)
            continue;
        limit = rubyIndent(text);
        QString name;
        if (rubyTypeName(text, &name))
            return at;
    }
    return 0;
}

int typeLast(const QStringList &lines, int opened)
{
    if (rubyClosed(lines.at(opened - 1)))
        return opened;
    const int indent = rubyIndent(lines.at(opened - 1));
    for (int at = opened + 1; at <= lines.size(); ++at) {
        if (rubyIndent(lines.at(at - 1)) <= indent && rubyEndLine(lines.at(at - 1)))
            return at;
    }
    return lines.size();
}

bool bareCall(const QString &line, int at, int end)
{
    if (at > 0 && line.at(at - 1) == QLatin1Char('.'))
        return true;
    const int next = rubySkip(line, end);
    return next < line.size() && line.at(next) == QLatin1Char('(');
}

bool bareUse(const QString &line, int column, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return false;
        const int end = at + name.size();
        if (rubyWordHit(line, at, name) && column >= at && column < end)
            return !bareCall(line, at, end);
        from = qMax(end, at + 1);
    }
    return false;
}

void noteAssign(int at, int hover, int *before, int *after)
{
    if (at <= hover)
        *before = at;
    else if (*after == 0)
        *after = at;
}

// Nearest `@name =` at or above hover, else the first one below in that class.
int readerIvar(const QStringList &lines, int hover, const QString &name)
{
    const int opened = typeAt(lines, hover);
    if (opened <= 0)
        return 0;
    const int last = typeLast(lines, opened);
    bool reader = false;
    int before = 0;
    int after = 0;
    for (int at = opened; at <= last; ++at) {
        const QString text = lines.at(at - 1);
        if (rubyAttrOn(lines, at, name))
            reader = true;
        if (rubyIvarAssigned(text, name))
            noteAssign(at, hover, &before, &after);
    }
    return reader ? (before > 0 ? before : after) : 0;
}

LangDef assignDef(const QStringList &lines, int line, const QString &path)
{
    LangDef def = rubyAt(lines, line, path);
    if (!rubyAssignOpen(def.signature))
        def.body.clear();
    return def;
}

int readerAt(const LangSpot &spot)
{
    if (spot.line < 1 || spot.name.isEmpty() || spot.name.at(0).isUpper() || spot.name.startsWith(QLatin1Char('@')))
        return 0;
    const QStringList lines = linesFor(spot.root, spot.path);
    if (spot.line > lines.size() || rubyAttrOn(lines, spot.line, spot.name)
        || !bareUse(lines.at(spot.line - 1), spot.column, spot.name))
        return 0;
    return readerIvar(lines, spot.line, spot.name);
}

} // namespace

bool rubyReaderExtra(const LangSpot &spot, LangDef *out)
{
    if (rubyLocalLine(spot) > 0)
        return false;
    const int at = readerAt(spot);
    if (at <= 0)
        return false;
    if (at == spot.line)
        *out = {};
    else
        *out = assignDef(linesFor(spot.root, spot.path), at, spot.path);
    return true;
}
