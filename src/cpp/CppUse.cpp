// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

#include "LangTune.hpp"

namespace {

bool wordAt(const QString &code, int at, const QString &name)
{
    QString word;
    return cppWordAt(code, at, &word) == at && word == name;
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

bool definesName(const QString &code, const QString &name)
{
    CppSig sig;
    if (cppFuncDecl(code, &sig) && sig.name == name)
        return true;
    QString found;
    char kind = 0;
    return cppTypeDecl(code, &found, &kind) && found == name;
}

bool callOn(const QString &code, const QString &name)
{
    int from = 0;
    while (from < code.size()) {
        const int at = code.indexOf(name, from);
        if (at < 0)
            return false;
        if (wordAt(code, at, name) && cppCall(code, at, name))
            return true;
        from = at + 1;
    }
    return false;
}

LangDef defHere(const QList<LangDef> &hits, const LangSpot &spot)
{
    for (const LangDef &def : hits) {
        if (def.path == spot.path && def.line == spot.line)
            return def;
    }
    return {};
}

bool betterUse(const LangDef &use, const LangDef &best, const QString &path)
{
    if (!best.found())
        return true;
    const bool useHere = use.path == path;
    const bool bestHere = best.path == path;
    if (useHere != bestHere)
        return useHere;
    if (use.path != best.path)
        return use.path < best.path;
    return use.line < best.line;
}

QList<LangDef> keptUses(const QList<LangDef> &uses, const LangDef &def)
{
    QList<LangDef> kept;
    for (const LangDef &use : uses) {
        if (langFor(use.path) != Lang::Cpp)
            continue;
        if (use.path == def.path && use.line == def.line)
            continue;
        kept.append(use);
    }
    return kept;
}

QList<LangDef> callUses(const QList<LangDef> &uses, const QString &name)
{
    QList<LangDef> calls;
    for (const LangDef &use : uses) {
        if (callOn(cppCode(use.signature), name))
            calls.append(use);
    }
    return calls;
}

LangDef pickUse(const QList<LangDef> &uses, const QString &path)
{
    LangDef best;
    for (const LangDef &use : uses) {
        if (betterUse(use, best, path))
            best = use;
    }
    return best;
}

void noteUse(const QStringList &lines, const QString &path, const QString &name, int line,
             QHash<QString, QList<LangDef>> *out)
{
    LangDef use;
    use.path = path;
    use.line = line;
    use.signature = lines.at(line - 1).trimmed();
    (*out)[name].append(use);
}

} // namespace

void cppUses(const QStringList &lines, const QString &path, const QStringList &names,
             QHash<QString, QList<LangDef>> *out)
{
    for (int line = 1; line <= lines.size(); ++line) {
        const QString code = cppCode(lines.at(line - 1));
        for (const QString &name : names) {
            if (!hasName(code, name) || definesName(code, name))
                continue;
            noteUse(lines, path, name, line, out);
        }
    }
}

LangDef cppUse(const LangSpot &spot)
{
    if (!langSought(spot.root, spot.name))
        return {};
    const bool fromOld = langOldSpot(spot);
    const LangDef mine = defHere(langHits(spot.root, spot.name, Lang::Cpp, fromOld), spot);
    if (!mine.found())
        return {};
    QList<LangDef> kept = keptUses(langUses(spot.root, spot.name, fromOld), mine);
    if (mine.signature.contains(QLatin1Char('('))) {
        const QList<LangDef> calls = callUses(kept, spot.name);
        if (!calls.isEmpty())
            kept = calls;
    }
    return pickUse(kept, spot.path);
}
