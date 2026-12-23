// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

#include "LangTune.hpp"

namespace {

bool fnSig(const LangDef &def)
{
    return def.signature.contains(QLatin1String("fn "));
}

bool macroSig(const LangDef &def)
{
    return def.signature.contains(QLatin1String("macro_rules"));
}

bool typeSig(const LangDef &def)
{
    const QString text = def.signature.trimmed();
    return text.contains(QLatin1String("struct ")) || text.contains(QLatin1String("enum "))
        || text.contains(QLatin1String("union ")) || text.contains(QLatin1String("trait "))
        || text.contains(QLatin1String("type ")) || text.contains(QLatin1String("mod "));
}

bool owns(const QString &owner, const QString &type)
{
    if (owner.isEmpty() || type.isEmpty())
        return false;
    if (owner == type)
        return true;
    return owner.endsWith(QLatin1String("::") + type) || type.endsWith(QLatin1String("::") + owner);
}

QList<LangDef> ownedBy(const QList<LangDef> &hits, const QString &type)
{
    QList<LangDef> owned;
    for (const LangDef &def : hits) {
        if (owns(def.owner, type))
            owned.append(def);
    }
    return owned;
}

QList<LangDef> whereSig(const QList<LangDef> &hits, bool (*keep)(const LangDef &))
{
    QList<LangDef> out;
    for (const LangDef &def : hits) {
        if (keep(def))
            out.append(def);
    }
    return out;
}

QList<LangDef> withBody(const QList<LangDef> &hits)
{
    QList<LangDef> body;
    for (const LangDef &def : hits) {
        if (!def.body.isEmpty())
            body.append(def);
    }
    return body.isEmpty() ? hits : body;
}

bool modulePath(const QString &path, const QString &name)
{
    return path.endsWith(QLatin1Char('/') + name + QStringLiteral(".rs"))
        || path.endsWith(QLatin1Char('/') + name + QStringLiteral("/mod.rs"))
        || path == name + QStringLiteral(".rs") || path == name + QStringLiteral("/mod.rs");
}

QList<LangDef> inModule(const QList<LangDef> &hits, const QString &name)
{
    QList<LangDef> found;
    for (const LangDef &def : hits) {
        if (modulePath(def.path, name) || def.owner == name)
            found.append(def);
    }
    return found;
}

bool localRecv(const QList<RustFn> &funcs, const QStringList &codes, const LangSpot &spot)
{
    const RustFn fn = rustFnAt(funcs, spot.line);
    if (fn.from <= 0)
        return false;
    return rustLocal(codes, fn, spot.line, spot.column, spot.receiver, nullptr).line > 0;
}

QList<LangDef> narrowed(const QList<LangDef> &hits, const LangSpot &spot, const RustReady &ready)
{
    if (spot.receiver.isEmpty())
        return hits;
    const QString type = rustRecv(ready.funcs, ready.codes, spot);
    if (!type.isEmpty()) {
        const QList<LangDef> owned = ownedBy(hits, type);
        if (!owned.isEmpty())
            return owned;
        if (localRecv(ready.funcs, ready.codes, spot))
            return {};
        return hits;
    }
    if (spot.receiver.at(0).isLower() && localRecv(ready.funcs, ready.codes, spot))
        return {};
    const QList<LangDef> mods = inModule(hits, spot.receiver);
    return mods.isEmpty() ? hits : mods;
}

LangDef pickKind(const QList<LangDef> &pool, const LangSpot &spot, const QString &code)
{
    if (rustMacro(code, spot.column, spot.name))
        return langPick(whereSig(pool, macroSig), spot.path);
    if (rustCall(code, spot.column, spot.name))
        return langPick(withBody(whereSig(pool, fnSig)), spot.path);
    if (!spot.name.isEmpty() && spot.name.at(0).isUpper()) {
        const QList<LangDef> types = whereSig(pool, typeSig);
        if (!types.isEmpty())
            return langPick(types, spot.path);
    }
    return langPick(pool, spot.path);
}

void noteRust(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out)
{
    rustWalk(lines, path, out, nullptr);
}

LangDef rustChoose(const QList<LangDef> &hits, const LangSpot &spot)
{
    if (hits.isEmpty())
        return {};
    const RustReady ready = rustReady(spot.root, spot.path);
    const QList<LangDef> pool = narrowed(hits, spot, ready);
    if (pool.isEmpty())
        return {};
    const QString code = spot.line >= 1 && spot.line <= ready.codes.size() ? ready.codes.at(spot.line - 1) : QString();
    return pickKind(pool, spot, code);
}

void rustReset(int ticket)
{
    Q_UNUSED(ticket);
    rustForget();
}

} // namespace

const LangTune *rustLayer()
{
    static const LangTune tune = {
        .lang = Lang::Rust,
        .method = true,
        .variable = true,
        .type = true,
        .extra = rustExtra,
        .choose = rustChoose,
        .note = noteRust,
        .use = rustUses,
        .reset = rustReset,
        .open = rustOpen,
    };
    return &tune;
}
