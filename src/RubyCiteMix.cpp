// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include "LangTune.hpp"

namespace {

bool soleDef(const QString &root, const LangDef &def, const QString &name)
{
    for (const LangDef &hit : langHits(root, name, Lang::Ruby)) {
        if (defSig(hit) && (hit.path != def.path || hit.line != def.line))
            return false;
    }
    return true;
}

LangDef pickMix(const QList<LangDef> &uses, const QString &owner, const QString &name)
{
    LangDef spec;
    for (const LangDef &use : uses) {
        if (rubyForeignCall(use.signature, name, owner))
            continue;
        if (!rubySpecPath(use.path))
            return use;
        if (!spec.found())
            spec = use;
    }
    return spec;
}

} // namespace

// From a local's assignment (or block parameter), the first later use in that method.
LangDef rubyLocalUse(const LangSpot &spot)
{
    const int bind = rubyLocalBind(spot);
    if (bind <= 0)
        return {};
    const QStringList lines = linesFor(spot.root, spot.path);
    for (int at = bind + 1; at <= rubyMethodLastAt(spot); ++at) {
        if (!rubyBareName(lines.at(at - 1), spot.name))
            continue;
        LangDef use;
        use.path = spot.path;
        use.line = at;
        use.signature = lines.at(at - 1);
        return use;
    }
    return {};
}

// Sole method on a module that is include/prepend'd — e.g. Exchangable#order_volume → ask.order_volume.
LangDef rubyMixUse(const QString &root, const QList<LangDef> &uses, const LangDef &def, const QString &name)
{
    if (name.isEmpty() || name.at(0).isUpper() || def.owner.isEmpty())
        return {};
    langEnsure(root, def.owner);
    if (rubyHosts(def.owner).isEmpty() || !soleDef(root, def, name))
        return {};
    return pickMix(uses, def.owner, name);
}
