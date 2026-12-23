// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

#include "LangTune.hpp"

namespace {

bool wordEdge(const QString &code, int at, int end)
{
    const bool left = at == 0 || !rustWord(code.at(at - 1));
    const bool right = end >= code.size() || !rustWord(code.at(end));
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

bool itemName(const QString &code, const QString &name)
{
    RustItem item;
    if (rustItem(code, &item) && item.name == name)
        return true;
    QString found;
    return (rustField(code, &found) || rustVariant(code, &found)) && found == name;
}

bool pieceEnd(const QString &body, int at)
{
    return at == body.size() || body.at(at) == QLatin1Char(',') || body.at(at) == QLatin1Char('}');
}

bool bodyName(const QString &code, const QString &name)
{
    const int open = code.indexOf(QLatin1Char('{'));
    if (open < 0)
        return false;
    const QString body = code.mid(open + 1);
    int from = 0;
    for (int at = 0; at <= body.size(); ++at) {
        if (!pieceEnd(body, at))
            continue;
        if (itemName(body.mid(from, at - from), name))
            return true;
        from = at + 1;
    }
    return false;
}

bool definesName(const QString &code, const QString &name)
{
    return itemName(code, name) || bodyName(code, name);
}

LangDef defHere(const QList<LangDef> &hits, const LangSpot &spot)
{
    for (const LangDef &def : hits) {
        if (def.path == spot.path && def.line == spot.line)
            return def;
    }
    return {};
}

QList<LangDef> otherUses(const QList<LangDef> &uses, const LangDef &def)
{
    QList<LangDef> kept;
    for (const LangDef &use : uses) {
        if (langFor(use.path) != Lang::Rust)
            continue;
        if (use.path == def.path && use.line == def.line)
            continue;
        kept.append(use);
    }
    return kept;
}

} // namespace

void rustUses(const QStringList &lines, const QString &path, const QStringList &names,
              QHash<QString, QList<LangDef>> *out)
{
    const QStringList codes = rustCodes(lines);
    for (int line = 1; line <= codes.size(); ++line) {
        const QString code = codes.at(line - 1);
        for (const QString &name : names) {
            if (!hasName(code, name) || definesName(code, name))
                continue;
            LangDef use;
            use.path = path;
            use.line = line;
            use.signature = lines.at(line - 1).trimmed();
            (*out)[name].append(use);
        }
    }
}

LangDef rustUse(const LangSpot &spot)
{
    if (!langSought(spot.root, spot.name))
        return {};
    const LangDef mine = defHere(langHits(spot.root, spot.name, Lang::Rust), spot);
    if (!mine.found())
        return {};
    return langPick(otherUses(langUses(spot.root, spot.name), mine), spot.path);
}
