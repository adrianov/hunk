// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GoNav.hpp"

#include "LangLex.hpp"
#include "LangTune.hpp"
#include "RubyDetail.hpp"
#include "SyntaxRule.hpp"

const LangTune *goLayer();

namespace {

bool funcSig(const LangDef &def)
{
    return def.signature.startsWith(QLatin1String("func "));
}

// A capitalized name prefers the type it names over same-named members.
bool typeSig(const LangDef &def)
{
    return def.signature.startsWith(QLatin1String("type "));
}

// Go defs live only in Go files.
bool goPath(const QString &path)
{
    return langFor(path) == Lang::Go;
}

LangDef goChoose(const QList<LangDef> &hits, const LangSpot &spot)
{
    return langChoose(hits, spot, goLayer());
}

void noteGo(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out)
{
    goWalk(lines, path, out);
}

} // namespace

const LangTune *goLayer()
{
    static const LangTune tune = {
        .lang = Lang::Go,
        .method = true,
        .variable = true,
        .type = true,
        .choose = goChoose,
        .note = noteGo,
        .use = goUsesNote,
        .edge = goWordEdge,
        .path = goPath,
        .callable = funcSig,
        .word = goWord,
        .typeSig = typeSig,
    };
    return &tune;
}

LangDef goUse(const LangSpot &spot)
{
    return langUsePick(spot, goLayer());
}

void goUsesNote(const QStringList &lines, const QString &path, const QStringList &names,
                QHash<QString, QList<LangDef>> *uses)
{
    goWalk(lines, path, nullptr, uses, &names);
}
