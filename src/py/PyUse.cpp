// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangLex.hpp"
#include "PyNav.hpp"

#include "LangTune.hpp"

namespace {

bool wordEdge(const QString &code, int at, int end)
{
    return langWordEdge(code, at, end, pyWord);
}

// A Python name never opens a use from another language's file.
bool pyInLang(const QString &path)
{
    return langFor(path) == Lang::Py;
}

} // namespace

void pyUses(const QStringList &lines, const QString &path, const QStringList &names,
            QHash<QString, QList<LangDef>> *out)
{
    PyText text;
    for (int line = 1; line <= lines.size(); ++line) {
        const QString code = pyCode(lines.at(line - 1), &text);
        char kind = 0;
        const QString declared = pyDeclName(code, &kind);
        for (const QString &name : names) {
            if (name == declared || !langHasName(code, name, wordEdge))
                continue;
            LangDef def;
            def.path = path;
            def.line = line;
            // The popup shows the use line, like the C++, Rust, Swift, and Ruby walkers.
            def.signature = lines.at(line - 1).trimmed();
            (*out)[name].append(def);
        }
    }
}

// Python picks through langPick's folder proximity; the def and kept machinery
// stay shared with the other layers.
LangDef pyUse(const LangSpot &spot)
{
    const bool sought = langReadyFor(spot.root, spot.name, spot.old);
    const LangDef def = langDefHere(sought ? langHitsFor(spot, Lang::Py) : langHereHits(spot, Lang::Py), spot);
    if (!def.found())
        return {};
    const QList<LangDef> uses = sought ? langUsesFor(spot) : langHereUses(spot);
    return langPick(langKeptUses(uses, def, pyInLang), spot.path);
}
