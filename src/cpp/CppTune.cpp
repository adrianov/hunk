// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

bool funcSig(const LangDef &def)
{
    const int paren = def.signature.indexOf(QLatin1Char('('));
    if (paren < 0)
        return false;
    const int eq = def.signature.indexOf(QLatin1Char('='));
    return eq < 0 || eq > paren;
}

bool typeSig(const LangDef &def)
{
    const QString text = def.signature.trimmed();
    return text.startsWith(QLatin1String("class ")) || text.startsWith(QLatin1String("struct "))
        || text.startsWith(QLatin1String("enum ")) || text.startsWith(QLatin1String("union "))
        || text.startsWith(QLatin1String("using "));
}

bool owns(const QString &owner, const QString &type)
{
    if (owner.isEmpty() || type.isEmpty())
        return false;
    if (owner == type)
        return true;
    const int cut = type.lastIndexOf(QLatin1String("::"));
    const QString tail = cut < 0 ? type : type.mid(cut + 2);
    return owner == tail || type.endsWith(QLatin1String("::") + owner);
}

QList<LangDef> ownedBy(const QList<LangDef> &hits, const QString &type)
{
    QList<LangDef> owned;
    for (const LangDef &def : hits)
        if (owns(def.owner, type))
            owned.append(def);
    return owned;
}

QList<LangDef> whereSig(const QList<LangDef> &hits, bool (*keep)(const LangDef &))
{
    QList<LangDef> out;
    for (const LangDef &def : hits)
        if (keep(def))
            out.append(def);
    return out;
}

bool headerPath(const QString &path)
{
    return path.endsWith(QLatin1String(".h")) || path.endsWith(QLatin1String(".hpp")) || path.endsWith(QLatin1String(".hh"));
}

LangDef pickCpp(const QList<LangDef> &hits, const QString &path)
{
    const LangDef picked = langPick(hits, path);
    if (picked.found() || hits.size() < 2)
        return picked;
    QList<LangDef> sources;
    for (const LangDef &def : hits) {
        if (!headerPath(def.path))
            sources.append(def);
    }
    if (sources.isEmpty() || sources.size() == hits.size())
        return {};
    return langPick(sources, path);
}

QList<LangDef> narrowed(const QList<LangDef> &hits, const LangSpot &spot, const QStringList &lines)
{
    if (!spot.receiver.isEmpty()) {
        const QString type = lines.isEmpty() ? QString() : cppRecv(lines, spot);
        return type.isEmpty() ? QList<LangDef>() : ownedBy(hits, type);
    }
    if (spot.line < 1 || spot.line > lines.size())
        return hits;
    const QList<LangDef> ours = ownedBy(hits, cppFuncAt(cppFuncs(lines), spot.line).owner);
    return ours.isEmpty() ? hits : ours;
}

QList<LangDef> variables(const QList<LangDef> &hits)
{
    QList<LangDef> vars;
    for (const LangDef &def : hits) {
        if (!funcSig(def) && !typeSig(def))
            vars.append(def);
    }
    return vars;
}

LangDef pickKind(const QList<LangDef> &pool, const LangSpot &spot, const QString &code)
{
    if (cppCall(code, spot.column, spot.name))
        return pickCpp(whereSig(pool, funcSig), spot.path);
    if (!spot.name.isEmpty() && spot.name.at(0).isUpper()) {
        const QList<LangDef> types = whereSig(pool, typeSig);
        if (!types.isEmpty())
            return pickCpp(types, spot.path);
    }
    const QList<LangDef> vars = variables(pool);
    if (!vars.isEmpty())
        return pickCpp(vars, spot.path);
    return pickCpp(pool, spot.path);
}

void noteCpp(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out)
{
    cppWalk(lines, path, out, nullptr);
}

bool missCall(const LangSpot &spot)
{
    if (spot.name.isEmpty() || spot.name.at(0).isUpper() || spot.line < 1)
        return false;
    const QStringList lines = linesFor(spot.root, spot.path);
    if (spot.line > lines.size())
        return false;
    const QString code = cppCode(lines.at(spot.line - 1));
    return cppCall(code, spot.column, spot.name) || cppDotted(code, spot.column, spot.name);
}

LangDef pickHits(const QList<LangDef> &hits, const LangSpot &spot)
{
    if (hits.isEmpty())
        return {};
    const QStringList lines = linesFor(spot.root, spot.path);
    const QList<LangDef> pool = narrowed(hits, spot, lines);
    if (pool.isEmpty())
        return {};
    const QString code = spot.line >= 1 && spot.line <= lines.size() ? cppCode(lines.at(spot.line - 1)) : QString();
    return pickKind(pool, spot, code);
}

LangDef cppChoose(const QList<LangDef> &hits, const LangSpot &spot)
{
    const LangDef picked = pickHits(hits, spot);
    if (picked.found() || missCall(spot))
        return picked;
    return cppInclude(spot);
}

} // namespace

const LangTune *cppLayer()
{
    static const LangTune tune = {
        .lang = Lang::Cpp,
        .method = true,
        .variable = true,
        .type = true,
        .extra = cppExtra,
        .choose = cppChoose,
        .note = noteCpp,
        .use = cppUses,
        .reset = cppHeadReset,
    };
    return &tune;
}
