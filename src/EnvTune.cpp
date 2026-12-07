// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

namespace {

// ENV['KEY'], ENV["KEY"], ENV.fetch('KEY', ...), or ENV.fetch("KEY", ...).
bool envCall(const QString &line, const QString &name)
{
    if (!line.contains(QLatin1String("ENV")))
        return false;
    return line.contains(QLatin1Char('\'') + name + QLatin1Char('\''))
        || line.contains(QLatin1Char('"') + name + QLatin1Char('"'));
}

LangDef pickEnv(const QList<LangDef> &uses, const QString &path, const QString &name)
{
    QList<LangDef> hits;
    for (const LangDef &use : uses) {
        if (envCall(use.signature, name))
            hits.append(use);
    }
    if (hits.isEmpty())
        return {};
    if (const LangDef pick = langPick(hits, path); pick.found())
        return pick;
    return hits.constFirst();
}

// A .env key opens the ENV.fetch or ENV[] line that reads it.
bool envExtra(const LangSpot &spot, LangDef *out)
{
    langEnsure(spot.root, spot.name);
    *out = pickEnv(langUses(spot.root, spot.name), spot.path, spot.name);
    return out->found();
}

} // namespace

const LangTune *envLayer()
{
    static const LangTune tune = {
        .lang = Lang::Env,
        .type = true,
        .extra = envExtra,
    };
    return &tune;
}
