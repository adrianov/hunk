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

bool bareCall(const QString &line, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return false;
        if (rubyWordHit(line, at, name) && (at < 1 || line.at(at - 1) != QLatin1Char('.')))
            return true;
        from = at + 1;
    }
    return false;
}

QString receiverAt(const QString &line, int at)
{
    if (at < 1 || line.at(at - 1) != QLatin1Char('.'))
        return {};
    int start = at - 1;
    while (start > 0 && rubyWordChar(line.at(start - 1)))
        --start;
    return line.mid(start, at - 1 - start);
}

bool ownReceiver(const QString &receiver, const QString &owner)
{
    if (receiver.isEmpty() || !receiver.at(0).isUpper())
        return true;
    return rubyOwns(owner, receiver);
}

} // namespace

bool rubyForeignCall(const QString &line, const QString &name, const QString &owner)
{
    int from = 0;
    bool foreign = false;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return foreign;
        if (!rubyNameHit(line, at, name)) {
            from = at + 1;
            continue;
        }
        if (ownReceiver(receiverAt(line, at), owner))
            return false;
        foreign = true;
        from = at + name.size();
    }
    return foreign;
}

// Mixin hook: bare call in a mixed-in module that also defines this method, such as
// Caching::Base calling cache_init_params for a class that prepends it.
bool rubyHookUse(const QString &root, const LangDef &use, const LangDef &def, const QString &name)
{
    if (name.isEmpty() || name.at(0).isUpper() || def.owner.isEmpty() || !bareCall(use.signature, name))
        return false;
    for (const LangDef &hit : langHits(root, name, Lang::Ruby)) {
        if (hit.path != use.path || !defSig(hit) || hit.owner.isEmpty())
            continue;
        if (hit.owner == def.owner || rubyHosts(hit.owner).contains(def.owner))
            return true;
    }
    return false;
}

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
        use.body = rubyCaseText(lines, at);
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
