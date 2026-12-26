// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"

#include "CppNav.hpp"
#include "LangTune.hpp"
#include "RubyDetail.hpp"
#include "RustNav.hpp"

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

} // namespace

bool langReady(const QString &root, const QString &path)
{
    const LangTune *tune = langTune(langFor(path));
    if (!tune || !tune->note)
        return true;
    return langCached(root);
}

LangSpot defSpot(const QString &root, const QString &path, int line, int column, const QString &name,
                 const QString &receiver, bool onDef)
{
    LangSpot spot;
    spot.root = root;
    spot.path = path;
    spot.line = line;
    spot.column = column;
    spot.name = name;
    spot.receiver = receiver;
    spot.onDef = onDef;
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
        return showDef(tune, spot, extra);
    const QList<LangDef> hits = langHits(spot.root, spot.name, tune->lang);
    if (hereDef(hits, spot))
        return {};
    if (tune->choose)
        return showDef(tune, spot, tune->choose(hits, spot));
    return showDef(tune, spot, langPick(hits, spot.path));
}

LangDef rubyLookupUse(const LangSpot &spot);

LangDef lookupUse(const LangSpot &spot)
{
    if (langFor(spot.path) == Lang::Rust)
        return rustUse(spot);
    if (langFor(spot.path) == Lang::Cpp)
        return cppUse(spot);
    return rubyLookupUse(spot);
}
