// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include "RubyDetail.hpp"

#include <QRegularExpression>

namespace {

// ENV['KEY'], ENV["KEY"], ENV.fetch('KEY', ...), or ENV.fetch("KEY", ...).
bool envCall(const QString &line, const QString &name)
{
    static const QRegularExpression re(
        QStringLiteral(R"((?<!\w)ENV\s*(?:\[\s*|\.fetch\s*\(?\s*)(['"])([^'"]+)\1)"));
    for (auto it = re.globalMatch(line); it.hasNext();) {
        if (it.next().captured(2) == name)
            return true;
    }
    return false;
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

// A .env key opens the ENV.fetch or ENV[] line that reads it, or the whole case
// when that read is a when line.
bool envExtra(const LangSpot &spot, LangDef *out)
{
    langEnsure(spot.root, spot.name);
    *out = rubyShownUse(pickEnv(langUsesFor(spot), spot.path, spot.name));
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
