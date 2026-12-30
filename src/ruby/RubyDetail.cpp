// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

int defLine(const QStringList &lines, int line)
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

int methodLast(const QStringList &lines, int opened)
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

bool defSig(const LangDef &def)
{
    QString name;
    return rubyDefName(def.signature.section(QLatin1Char('\n'), 0, 0), &name);
}

bool rubyBlockOpen(const QString &signature)
{
    for (int from = 0; from < signature.size();) {
        const int at = signature.indexOf(QLatin1String(" do"), from);
        if (at < 0)
            break;
        const int end = at + 3;
        if (end >= signature.size() || !rubyWordChar(signature.at(end)))
            return true;
        from = end;
    }
    const QString trimmed = signature.trimmed();
    return trimmed.endsWith(QLatin1Char('{')) || trimmed.endsWith(QLatin1String("{|"));
}

bool rubySpecPath(const QString &path)
{
    return path.startsWith(QLatin1String("spec/")) || path.startsWith(QLatin1String("test/"))
        || path.contains(QLatin1String("/spec/")) || path.contains(QLatin1String("/test/"));
}

QString constBefore(const QString &text, int dot)
{
    int at = dot;
    while (at > 0 && rubyWordChar(text.at(at - 1)))
        --at;
    return rubyConst(text, at, dot);
}

bool keepOwner(QString *found, const QString &owner)
{
    if (owner.isEmpty())
        return true;
    if (!found->isEmpty() && *found != owner)
        return false;
    *found = owner;
    return true;
}

bool plainName(const QString &name)
{
    return !name.isEmpty() && name.at(0).isLower() && name.indexOf('.') < 0 && name.indexOf(':') < 0;
}

RubyBound rubyBound(const LangSpot &spot)
{
    RubyBound bound;
    if (spot.line < 1)
        return bound;
    bound.lines = linesFor(spot);
    if (spot.line > bound.lines.size())
        return bound;
    bound.opened = defLine(bound.lines, spot.line);
    if (bound.opened <= 0)
        return bound;
    bound.last = methodLast(bound.lines, bound.opened);
    return bound;
}

bool rubyNameHit(const QString &line, int at, const QString &name)
{
    if (!rubyWordHit(line, at, name))
        return false;
    const int end = at + name.size();
    return end >= line.size() || (line.at(end) != QLatin1Char('?') && line.at(end) != QLatin1Char('!'));
}

int rubyNameAt(const QString &line, int column, const QString &name)
{
    if (column >= 0 && column < line.size() && rubyNameHit(line, column, name))
        return column;
    if (column > 0 && rubyNameHit(line, column - 1, name))
        return column - 1;
    const int found = line.indexOf(name);
    return found >= 0 && rubyNameHit(line, found, name) ? found : -1;
}
