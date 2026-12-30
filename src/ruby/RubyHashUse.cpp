// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool shortKey(const QString &text, int end)
{
    const int value = rubySkip(text, end + 1);
    if (value >= text.size())
        return true;
    const QChar next = text.at(value);
    return next == QLatin1Char(',') || next == QLatin1Char(')') || next == QLatin1Char('}')
        || next == QLatin1Char(']');
}

bool labelAt(const QString &line, int at, const QString &name)
{
    const int end = at + name.size();
    return at >= 0 && end < line.size() && line.at(end) == QLatin1Char(':')
        && (end + 1 >= line.size() || line.at(end + 1) != QLatin1Char(':')) && !shortKey(line, end);
}

bool markedName(const QString &line, int at, int end)
{
    if (at >= 1 && line.at(at - 1) == QLatin1Char(':') && (at < 2 || line.at(at - 2) != QLatin1Char(':')))
        return true;
    return end < line.size() && line.at(end) == QLatin1Char(':');
}

bool callUse(const QString &line, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return rubyCallbackUse(line, name);
        if (rubyNameHit(line, at, name) && !markedName(line, at, at + name.size()))
            return true;
        from = at + qMax(1, name.size());
    }
    return rubyCallbackUse(line, name);
}

} // namespace

QList<LangDef> rubyHashCalls(const QList<LangDef> &uses, const QString &name)
{
    QList<LangDef> calls;
    for (const LangDef &use : uses) {
        if (callUse(use.signature, name))
            calls.append(use);
    }
    return calls;
}

LangDef rubyHashUse(const LangSpot &spot, const LangDef &mine, const QList<LangDef> &uses)
{
    LangDef best;
    int bestScore = 0;
    for (const LangDef &use : uses) {
        if ((use.path == mine.path && use.line == mine.line) || !rubyHashUseLine(use.signature, spot.name))
            continue;
        int score = rubySpecPath(use.path) ? 1 : 2;
        const QString tail = mine.owner.section(QStringLiteral("::"), -1);
        if (!mine.owner.isEmpty() && (use.signature.contains(mine.owner) || use.signature.contains(tail)))
            score += 2;
        if (score <= bestScore)
            continue;
        best = use;
        bestScore = score;
    }
    return best;
}

bool rubyHashUseLine(const QString &line, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return false;
        if (rubyNameHit(line, at, name) && rubyHashReadAt(line, at))
            return true;
        from = at + qMax(1, name.size());
    }
    return false;
}

bool rubyHashQuiet(const LangSpot &spot)
{
    const QStringList lines = linesFor(spot);
    if (spot.line < 1 || spot.line > lines.size() || spot.name.isEmpty())
        return false;
    const QString line = lines.at(spot.line - 1);
    return labelAt(line, rubyNameAt(line, spot.column, spot.name), spot.name)
        && !rubyHashOn(lines, spot.line, spot.name);
}

LangDef rubyHashCite(const LangSpot &spot, const LangDef &mine, const QList<LangDef> &uses)
{
    if (rubyHashQuiet(spot))
        return {};
    return rubyHashUse(spot, mine, uses);
}

bool rubyHashExtra(const LangSpot &spot, LangDef *out)
{
    if (!rubyHashQuiet(spot))
        return false;
    *out = {};
    return true;
}
