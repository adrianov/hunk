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

bool hasWord(const QString &text, const QString &name)
{
    int from = 0;
    while (from < text.size()) {
        const int at = text.indexOf(name, from);
        if (at < 0)
            return false;
        if (rubyWordHit(text, at, name))
            return true;
        from = at + 1;
    }
    return false;
}

bool namesOwner(const QString &text, const QString &owner)
{
    if (hasWord(text, owner))
        return true;
    const int cut = owner.lastIndexOf(QLatin1String("::"));
    return cut >= 0 && hasWord(text, owner.mid(cut + 2));
}

bool ownedUse(const LangDef &use, const LangDef &def, const QString &name)
{
    if (!methodName(name))
        return true;
    if (!def.owner.isEmpty() && rubyForeignCall(use.signature, name, def.owner))
        return false;
    if (def.owner.isEmpty() || use.path == def.path)
        return true;
    return namesOwner(use.signature, def.owner) || namesOwner(use.owner, def.owner);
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

// Mixin hook: bare call in a file that also defines this method, such as Caching::Base#hash_key.
bool hookUse(const QString &root, const LangDef &use, const QString &name)
{
    if (!methodName(name) || !bareCall(use.signature, name))
        return false;
    for (const LangDef &hit : langHits(root, name, Lang::Ruby)) {
        if (hit.path == use.path && defSig(hit))
            return true;
    }
    return false;
}

int useRank(const QString &root, const LangDef &use, const LangDef &def, const QString &name)
{
    if (use.path == def.path && use.line == def.line)
        return 0;
    if (ownedUse(use, def, name)) {
        if (rubySpecPath(use.path))
            return 1;
        int score = use.path == def.path ? 2 : 4;
        if (methodName(name) && use.signature.contains(QStringLiteral(".") + name))
            score += 2;
        return score;
    }
    if (hookUse(root, use, name))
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

LangDef mineAt(const LangSpot &spot)
{
    const LangTune *tune = langTune(langFor(spot.path));
    if (!tune || !tune->use || !langSought(spot.root, spot.name))
        return {};
    const LangDef mine = defHere(langHits(spot.root, spot.name, tune->lang), spot);
    return canCite(mine) ? mine : LangDef();
}

LangDef initUse(const LangSpot &spot, const LangDef &mine)
{
    if (mine.owner.isEmpty() || !langSought(spot.root, mine.owner))
        return {};
    return bestUse(spot.root, langUses(spot.root, mine.owner), mine, {}, true);
}

} // namespace

bool rubyDeclared(const LangSpot &spot)
{
    if (spot.line < 1 || spot.name.isEmpty())
        return false;
    const QStringList lines = linesFor(spot.root, spot.path);
    if (spot.line > lines.size())
        return false;
    QString name;
    const QString &text = lines.at(spot.line - 1);
    if (rubyDefName(text, &name) && name == spot.name)
        return true;
    if (!rubyTypeName(text, &name))
        return false;
    return name == spot.name || name.endsWith(QLatin1String("::") + spot.name);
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

LangDef lookupUse(const LangSpot &spot)
{
    if (const LangDef local = rubyLocalUse(spot); local.found())
        return local;
    const LangDef mine = mineAt(spot);
    if (!mine.found())
        return {};
    if (spot.name == QLatin1String("initialize"))
        return initUse(spot, mine);
    return bestUse(spot.root, langUses(spot.root, spot.name), mine, spot.name, false);
}
