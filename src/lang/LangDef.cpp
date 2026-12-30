// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"

#include "CppNav.hpp"
#include "LangTune.hpp"
#include "RubyDetail.hpp"
#include "RustNav.hpp"
#include "SwiftNav.hpp"

namespace {

bool hereDef(const QList<LangDef> &hits, const LangSpot &spot)
{
    for (const LangDef &def : hits) {
        if (def.path == spot.path && def.line == spot.line)
            return true;
    }
    return false;
}

LangDef showDef(const LangTune *tune, const LangSpot &spot, const LangDef &def)
{
    return tune->open ? tune->open(spot.root, def) : def;
}

// Marks a left-pane hit so the jump stays on that side. Labels "(previous)" only when the worktree lost the name.
LangDef sideHit(LangDef def, const LangSpot &spot, bool gone)
{
    if (!def.found() || !langOldSpot(spot))
        return def;
    def.old = true;
    def.prior = def.prior || gone;
    return def;
}

bool goneName(const QString &root, const QString &name, Lang lang)
{
    const QList<LangDef> hits = langHits(root, name, lang);
    return hits.isEmpty() || hits.constFirst().prior;
}

bool goneUse(const QString &root, const QString &name)
{
    const QList<LangDef> uses = langUses(root, name);
    return uses.isEmpty() || uses.constFirst().prior;
}

LangDef pickHits(const LangTune *tune, const LangSpot &spot, const QList<LangDef> &hits)
{
    if (hereDef(hits, spot))
        return {};
    return tune->choose ? tune->choose(hits, spot) : langPick(hits, spot.path);
}

LangDef pickDef(const LangTune *tune, const LangSpot &spot)
{
    return pickHits(tune, spot, langHitsFor(spot, tune->lang));
}

LangDef pickHere(const LangTune *tune, const LangSpot &spot)
{
    LangDef def = pickHits(tune, spot, langHereHits(spot, tune->lang));
    if (def.found() && spot.old)
        def.old = true;
    return def;
}

LangDef readyDef(const LangTune *tune, const LangSpot &spot)
{
    const LangDef indexed = pickDef(tune, spot);
    if (indexed.found() || langReadyFor(spot.root, spot.name, spot.old))
        return indexed;
    return pickHere(tune, spot);
}

} // namespace

bool langOldSpot(const LangSpot &spot)
{
    if (!spot.old || !langOldSought(spot.root, spot.name))
        return false;
    const LangTune *tune = langTune(langFor(spot.path));
    const Lang lang = tune ? tune->lang : Lang::None;
    return !langOldHits(spot.root, spot.name, lang).isEmpty()
        || !langOldUses(spot.root, spot.name).isEmpty();
}

bool langReady(const QString &root, const QString &path)
{
    const LangTune *tune = langTune(langFor(path));
    if (!tune || !tune->note)
        return true;
    return langCached(root);
}

LangSpot defSpot(const QString &root, const QString &path, int line, int column, const QString &name,
                 const QString &receiver, bool onDef, bool old)
{
    LangSpot spot;
    spot.root = root;
    spot.path = path;
    spot.line = line;
    spot.column = column;
    spot.name = name;
    spot.receiver = receiver;
    spot.onDef = onDef;
    spot.old = old;
    return spot;
}

LangDef lookupDef(const LangSpot &spot)
{
    const LangTune *tune = langTune(langFor(spot.path));
    if (!tune || spot.name.isEmpty() || spot.root.isEmpty())
        return {};
    langEnsure(spot.root, spot.name);
    if (spot.onDef)
        return {};
    LangDef extra;
    if (tune->extra && tune->extra(spot, &extra))
        return sideHit(showDef(tune, spot, extra), spot,
                       goneName(spot.root, spot.name, tune->lang) && goneUse(spot.root, spot.name));
    return sideHit(showDef(tune, spot, readyDef(tune, spot)), spot, goneName(spot.root, spot.name, tune->lang));
}

LangDef rubyLookupUse(const LangSpot &spot);

LangDef lookupUse(const LangSpot &spot)
{
    LangDef use;
    if (langFor(spot.path) == Lang::Rust)
        use = rustUse(spot);
    else if (langFor(spot.path) == Lang::Cpp)
        use = cppUse(spot);
    else if (langFor(spot.path) == Lang::Swift)
        use = swiftUse(spot);
    else
        use = rubyShownUse(rubyLookupUse(spot));
    if (use.found() && spot.old && !langOldSpot(spot))
        use.old = true;
    return sideHit(use, spot, goneUse(spot.root, spot.name));
}
