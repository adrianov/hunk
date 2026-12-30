// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

bool methodName(const QString &name)
{
    return !name.isEmpty() && !name.at(0).isUpper();
}

bool ownedUse(const QString &root, const LangDef &use, const LangDef &def, const QString &name)
{
    if (!methodName(name))
        return true;
    if (!def.owner.isEmpty() && rubyForeignCall(use.signature, name, def.owner))
        return false;
    if (def.owner.isEmpty() || use.path == def.path)
        return true;
    return rubyCiteFit(root, use, name, def.owner);
}

int useRank(const QString &root, const LangDef &use, const LangDef &def, const QString &name)
{
    if (use.path == def.path && use.line == def.line)
        return 0;
    if (ownedUse(root, use, def, name)) {
        if (rubySpecPath(use.path))
            return 1;
        int score = use.path == def.path ? 2 : 4;
        if (methodName(name) && use.signature.contains(QStringLiteral(".") + name))
            score += 2;
        return score;
    }
    if (rubyHookUse(root, use, def, name))
        return rubySpecPath(use.path) ? 1 : 3;
    return 0;
}

LangDef bestUse(const QString &root, const QList<LangDef> &uses, const LangDef &def, const QString &name,
                bool onlyNew)
{
    LangDef best;
    int bestScore = 0;
    for (const LangDef &use : uses) {
        if (onlyNew && !use.signature.contains(QLatin1String(".new")))
            continue;
        const int score = useRank(root, use, def, name);
        if (score <= bestScore)
            continue;
        best = use;
        bestScore = score;
    }
    return best;
}

LangDef defHere(const QList<LangDef> &hits, const LangSpot &spot)
{
    for (const LangDef &def : hits) {
        if (def.path == spot.path && def.line == spot.line)
            return def;
    }
    return {};
}

bool canCite(const LangDef &mine)
{
    return mine.found() && !rubyNamedStart(mine.signature);
}

// Sole citeable def in this file when the visible def line and the index line disagree.
// A reader line is that method, same as a def, so the hover still opens a call.
LangDef pathMine(const QList<LangDef> &hits, const QString &path)
{
    LangDef found;
    for (const LangDef &hit : hits) {
        if (hit.path != path || (!defSig(hit) && !rubyAttrSig(hit.signature)) || !canCite(hit))
            continue;
        if (found.found())
            return {};
        found = hit;
    }
    return found;
}

QList<LangDef> citeHits(const LangSpot &spot)
{
    const LangTune *tune = langTune(langFor(spot.path));
    if (!tune)
        return {};
    if (langReadyFor(spot.root, spot.name, spot.old))
        return langHitsFor(spot, tune->lang);
    return langHereHits(spot, tune->lang);
}

QList<LangDef> citeUses(const LangSpot &spot)
{
    return langReadyFor(spot.root, spot.name, spot.old) ? langUsesFor(spot) : langHereUses(spot);
}

LangDef mineAt(const LangSpot &spot)
{
    const LangTune *tune = langTune(langFor(spot.path));
    if (!tune || !tune->use)
        return {};
    const QList<LangDef> hits = citeHits(spot);
    if (const LangDef mine = defHere(hits, spot); canCite(mine))
        return mine;
    return spot.onDef ? pathMine(hits, spot.path) : LangDef();
}

LangDef initUse(const LangSpot &spot, const LangDef &mine)
{
    if (mine.owner.isEmpty() || !langSought(spot.root, mine.owner))
        return {};
    LangSpot owner = spot;
    owner.name = mine.owner;
    return bestUse(spot.root, langUsesFor(owner), mine, {}, true);
}

LangDef citeCall(const LangSpot &spot, const LangDef &mine)
{
    const QList<LangDef> uses = citeUses(spot);
    if (rubyHashQuiet(spot) || rubyHashMine(spot, mine))
        return rubyHashCite(spot, mine, uses);
    const LangDef use = bestUse(spot.root, rubyHashCalls(uses, spot.name), mine, spot.name, false);
    if (use.found() || langReadyFor(spot.root, spot.name, spot.old))
        return use.found() ? use : rubyMixUse(spot.root, uses, mine, spot.name);
    return use;
}

} // namespace

bool rubyLineDeclares(const QString &text, const QString &name)
{
    if (name.isEmpty())
        return false;
    QString found;
    if (rubyDefName(text, &found) && found == name)
        return true;
    if (rubyAttrReader(text, name))
        return true;
    if (!rubyTypeName(text, &found))
        return false;
    return found == name || found.endsWith(QLatin1String("::") + name);
}

bool rubyDeclared(const LangSpot &spot)
{
    if (spot.onDef)
        return true;
    if (spot.line < 1 || spot.name.isEmpty())
        return false;
    const QStringList lines = linesFor(spot);
    if (spot.line > lines.size())
        return false;
    return rubyLineDeclares(lines.at(spot.line - 1), spot.name) || rubyAttrOn(lines, spot.line, spot.name)
        || rubyHashOn(lines, spot.line, spot.name);
}

QString moreUse(const LangSpot &spot)
{
    if (spot.name != QLatin1String("initialize"))
        return {};
    const LangDef mine = mineAt(spot);
    if (!mine.found() || mine.owner.isEmpty() || langSought(spot.root, mine.owner))
        return {};
    return mine.owner;
}

LangDef rubyLookupUse(const LangSpot &spot)
{
    if (const LangDef local = rubyLocalUse(spot); local.found())
        return local;
    const LangDef mine = mineAt(spot);
    if (!mine.found())
        return {};
    if (spot.name == QLatin1String("initialize"))
        return initUse(spot, mine);
    return citeCall(spot, mine);
}
