// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SwiftNav.hpp"

#include "CppNav.hpp"
#include "LangTune.hpp"

namespace {

bool wordEdge(const QString &code, int at, int end)
{
    const bool left = at == 0 || !swiftWord(code.at(at - 1));
    const bool right = end >= code.size() || !swiftWord(code.at(end));
    return left && right;
}

bool wordAt(const QString &code, int at, const QString &name)
{
    if (at < 0 || at + name.size() > code.size() || code.mid(at, name.size()) != name)
        return false;
    return wordEdge(code, at, at + name.size());
}

bool hasName(const QString &code, const QString &name)
{
    int from = 0;
    while (from < code.size()) {
        const int at = code.indexOf(name, from);
        if (at < 0)
            return false;
        if (wordAt(code, at, name))
            return true;
        from = at + 1;
    }
    return false;
}

// The hit that the hovered line declares, when there is one.
LangDef swiftOn(const QList<LangDef> &hits, const LangSpot &spot)
{
    for (const LangDef &hit : hits) {
        if (hit.path == spot.path && hit.line == spot.line)
            return hit;
    }
    return {};
}

QList<LangDef> swiftOther(const QList<LangDef> &uses, const LangDef &def)
{
    QList<LangDef> out;
    for (const LangDef &use : uses) {
        if (use.path != def.path || use.line != def.line)
            out.append(use);
    }
    return out;
}

} // namespace

void swiftUses(const QStringList &lines, const QString &path, const QStringList &names,
               QHash<QString, QList<LangDef>> *out)
{
    for (int line = 1; line <= lines.size(); ++line) {
        const QString code = cppCode(lines.at(line - 1));
        char kind = 0;
        const QString declared = swiftDeclName(code, &kind);
        for (const QString &name : names) {
            if (name == declared || !hasName(code, name))
                continue;
            LangDef def;
            def.path = path;
            def.line = line;
            // The popup shows the use line, like the C++, Rust, and Ruby walkers.
            def.signature = lines.at(line - 1).trimmed();
            (*out)[name].append(def);
        }
    }
}

LangDef swiftUse(const LangSpot &spot)
{
    const bool sought = langReadyFor(spot.root, spot.name, spot.old);
    const LangDef def = swiftOn(sought ? langHitsFor(spot, Lang::Swift) : langHereHits(spot, Lang::Swift), spot);
    if (!def.found())
        return {};
    const QList<LangDef> uses = sought ? langUsesFor(spot) : langHereUses(spot);
    return langPick(swiftOther(uses, def), spot.path);
}
