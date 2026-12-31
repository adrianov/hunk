// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

// Whether the code holds `name` as a whole word under the layer's edge rule.
bool langHasName(const QString &code, const QString &name, bool (*edge)(const QString &, int, int))
{
    int from = 0;
    while (from < code.size()) {
        const int at = code.indexOf(name, from);
        if (at < 0)
            return false;
        if (edge(code, at, at + name.size()))
            return true;
        from = at + 1;
    }
    return false;
}

namespace {

// Whether the name at `at` is called with ( after it.
bool langCallAt(const QString &code, int at, const QString &name, bool (*edge)(const QString &, int, int))
{
    int next = at + name.size();
    while (next < code.size() && code.at(next).isSpace())
        ++next;
    return next < code.size() && code.at(next) == QLatin1Char('(') && edge(code, at, next);
}

bool langCallOn(const QString &code, const QString &name, bool (*edge)(const QString &, int, int))
{
    int from = 0;
    while (from < code.size()) {
        const int at = code.indexOf(name, from);
        if (at < 0)
            return false;
        if (langCallAt(code, at, name, edge))
            return true;
        from = at + 1;
    }
    return false;
}

} // namespace

// The hit that the hovered line declares, when there is one.
LangDef langDefHere(const QList<LangDef> &hits, const LangSpot &spot)
{
    for (const LangDef &hit : hits) {
        if (hit.path == spot.path && hit.line == spot.line)
            return hit;
    }
    return {};
}

// Drops uses outside `keepPath`'s language and the def's own line.
QList<LangDef> langKeptUses(const QList<LangDef> &uses, const LangDef &def, bool (*keepPath)(const QString &))
{
    QList<LangDef> kept;
    for (const LangDef &use : uses) {
        if (keepPath && !keepPath(use.path))
            continue;
        if (use.path == def.path && use.line == def.line)
            continue;
        kept.append(use);
    }
    return kept;
}

// Index of the word start at the column, or -1 when the column holds no word.
int langNameStart(const QString &code, int column, bool (*word)(QChar))
{
    if (column < 0 || column >= code.size() || !word(code.at(column)))
        return -1;
    int at = column;
    while (at > 0 && word(code.at(at - 1)))
        --at;
    return at;
}

int langNameEnd(const QString &code, int column, bool (*word)(QChar))
{
    int end = column;
    while (end < code.size() && word(code.at(end)))
        ++end;
    return end;
}

// Whether the hovered name is the word at the column, called with ( after it.
bool langWordCall(const QString &code, int column, const QString &name, bool (*word)(QChar))
{
    const int at = langNameStart(code, column, word);
    if (at < 0)
        return false;
    const int end = langNameEnd(code, column, word);
    if (code.mid(at, end - at) != name)
        return false;
    int next = end;
    while (next < code.size() && code.at(next).isSpace())
        ++next;
    return next < code.size() && code.at(next) == QLatin1Char('(');
}

// A hovered call narrows the pool to the defs its classifier accepts.
QList<LangDef> langCalledPool(const QList<LangDef> &pool, const LangSpot &spot, const QString &code,
                              bool (*word)(QChar), bool (*callable)(const LangDef &))
{
    if (!langWordCall(code, spot.column, spot.name, word))
        return pool;
    const QList<LangDef> calls = langWhereSig(pool, callable);
    return calls.isEmpty() ? pool : calls;
}

namespace {

QList<LangDef> langCalls(const QList<LangDef> &kept, const QString &name, const LangTune *tune)
{
    QList<LangDef> calls;
    for (const LangDef &use : kept) {
        if (langCallOn(use.signature, name, tune->edge))
            calls.append(use);
    }
    return calls;
}

// Same file wins, then the lower path, then the earlier line.
bool betterUse(const LangDef &use, const LangDef &best, const QString &path)
{
    if (!best.found())
        return true;
    const bool useHere = use.path == path;
    const bool bestHere = best.path == path;
    if (useHere != bestHere)
        return useHere;
    if (use.path != best.path)
        return use.path < best.path;
    return use.line < best.line;
}

} // namespace

// Keeps the hits a `keep` classifier accepts.
QList<LangDef> langWhereSig(const QList<LangDef> &hits, bool (*keep)(const LangDef &))
{
    QList<LangDef> kept;
    for (const LangDef &def : hits) {
        if (keep(def))
            kept.append(def);
    }
    return kept;
}

// Notes the uses of `names` on one walked line; `declared` skips the def line.
void langUseNote(const QString &path, QHash<QString, QList<LangDef>> *uses, const QStringList *names, int line,
                 const QString &code, const QString &trimmed, const QString &declared,
                 bool (*edge)(const QString &, int, int))
{
    if (!uses || !names)
        return;
    for (const QString &name : *names) {
        if (name == declared || !langHasName(code, name, edge))
            continue;
        LangDef use;
        use.path = path;
        use.line = line;
        // The popup shows the use line, like the C++, Rust, and Swift walkers.
        use.signature = trimmed;
        (*uses)[name].append(use);
    }
}

// The use a hovered def opens: the layer's word edge and file predicate
// parameterize the call matching, its classifier narrows callable defs to
// call-shaped uses.
LangDef langUsePick(const LangSpot &spot, const LangTune *tune)
{
    const bool sought = langReadyFor(spot.root, spot.name, spot.old);
    const LangDef def = langDefHere(sought ? langHitsFor(spot, tune->lang) : langHereHits(spot, tune->lang), spot);
    if (!def.found())
        return {};
    QList<LangDef> kept = langKeptUses(sought ? langUsesFor(spot) : langHereUses(spot), def, tune->path);
    if (tune->callable && tune->callable(def)) {
        const QList<LangDef> calls = langCalls(kept, spot.name, tune);
        if (!calls.isEmpty())
            kept = calls;
    }
    LangDef best;
    for (const LangDef &use : kept) {
        if (betterUse(use, best, spot.path))
            best = use;
    }
    return best;
}
