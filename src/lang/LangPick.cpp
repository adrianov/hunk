// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangLex.hpp"
#include "LangTune.hpp"
#include "RubyDetail.hpp"

#include <QFileInfo>

#include <limits>

namespace {

QStringList folderParts(const QString &path)
{
    const QString folder = QFileInfo(path).path();
    if (folder.isEmpty() || folder == QLatin1String("."))
        return {};
    return folder.split(QLatin1Char('/'), Qt::SkipEmptyParts);
}

// Longer shared folder wins; among those, fewer extra folders on the definition.
int nearScore(const QString &from, const QString &to)
{
    const QStringList here = folderParts(from);
    const QStringList there = folderParts(to);
    int shared = 0;
    while (shared < here.size() && shared < there.size() && here.at(shared) == there.at(shared))
        ++shared;
    return shared * 1000 - (there.size() - shared);
}

} // namespace

// A capitalized name prefers the type or class it names over same-named
// members; no preference when the name is not capitalized or names no type.
LangDef langTypePick(const QList<LangDef> &pool, const LangSpot &spot, const LangTune *tune)
{
    if (spot.name.isEmpty() || !spot.name.at(0).isUpper())
        return {};
    const QList<LangDef> types = langWhereSig(pool, tune->typeSig);
    return types.isEmpty() ? LangDef{} : langPick(types, spot.path);
}

LangDef langChoose(const QList<LangDef> &hits, const LangSpot &spot, const LangTune *tune)
{
    if (hits.isEmpty())
        return {};
    const QStringList lines = linesFor(spot.root, spot.path);
    QList<LangDef> pool = hits;
    if (spot.line >= 1 && spot.line <= lines.size()) {
        const QString code = langCode(lines.at(spot.line - 1));
        pool = langCalledPool(hits, spot, code, tune->word, tune->callable);
    }
    if (pool.isEmpty())
        return {};
    const LangDef typed = langTypePick(pool, spot, tune);
    if (typed.found())
        return typed;
    return langPick(pool, spot.path);
}

LangDef langPick(const QList<LangDef> &defs, const QString &path)
{
    if (defs.isEmpty())
        return {};
    if (defs.size() == 1)
        return defs.constFirst();
    LangDef best;
    int bestScore = std::numeric_limits<int>::min();
    int ties = 0;
    for (const LangDef &def : defs) {
        if (def.path == path)
            return def;
        const int score = nearScore(path, def.path);
        if (score < bestScore)
            continue;
        if (score == bestScore) {
            ++ties;
            continue;
        }
        best = def;
        bestScore = score;
        ties = 1;
    }
    return ties == 1 ? best : LangDef();
}
