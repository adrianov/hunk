// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

QString localType(const QStringList &codes, const RustFn &fn, const LangSpot &spot, const QString &name)
{
    const RustBind bind = rustLocal(codes, fn, spot.line, spot.column, name, nullptr);
    const QString type = rustBindType(codes, bind, name);
    if (!type.isEmpty() || bind.line <= 0)
        return type;
    for (int at = bind.line + 1; at <= qMin(bind.line + 4, codes.size()); ++at) {
        const QString later = rustBindType(codes, RustBind{at, bind.start}, name);
        if (!later.isEmpty())
            return later;
    }
    return {};
}

bool fillLocal(const QStringList &lines, const QStringList &codes, const QList<RustFn> &funcs, const LangSpot &spot,
               LangDef *out)
{
    const RustFn fn = rustFnAt(funcs, spot.line);
    bool onDecl = false;
    const RustBind bind = rustLocal(codes, fn, spot.line, spot.column, spot.name, &onDecl);
    if (fn.from <= 0 || bind.line <= 0)
        return false;
    if (onDecl)
        return true;
    out->path = spot.path;
    out->line = bind.line;
    out->signature = lines.at(bind.line - 1).trimmed();
    return true;
}

bool fillSelf(const QList<RustFn> &funcs, const LangSpot &spot, LangDef *out)
{
    const QString owner = rustFnAt(funcs, spot.line).owner;
    if (owner.isEmpty())
        return false;
    langEnsure(spot.root, owner);
    *out = langPick(langHits(spot.root, owner, Lang::Rust), spot.path);
    return out->found();
}

bool skipName(const QString &code, const LangSpot &spot)
{
    return rustCall(code, spot.column, spot.name) || rustDotted(code, spot.column, spot.name)
        || rustMacro(code, spot.column, spot.name);
}

bool fillMod(const QStringList &lines, const QStringList &codes, const LangSpot &spot, LangDef *out)
{
    RustItem item;
    if (!rustItem(codes.at(spot.line - 1), &item) || item.kind != 'm' || item.name != spot.name)
        return false;
    LangDef def;
    def.path = spot.path;
    def.line = spot.line;
    def.signature = lines.at(spot.line - 1).trimmed();
    *out = rustOpen(spot.root, def);
    return out->found();
}

} // namespace

QString rustRecv(const QList<RustFn> &funcs, const QStringList &codes, const LangSpot &spot)
{
    if (spot.receiver.isEmpty())
        return {};
    const RustFn fn = rustFnAt(funcs, spot.line);
    if (spot.receiver == QLatin1String("self") || spot.receiver == QLatin1String("Self"))
        return fn.owner;
    if (spot.receiver.at(0).isUpper())
        return spot.receiver;
    return fn.from <= 0 ? QString() : localType(codes, fn, spot, spot.receiver);
}

bool rustExtra(const LangSpot &spot, LangDef *out)
{
    if (spot.name.isEmpty() || spot.line < 1)
        return false;
    const RustReady ready = rustReady(spot.root, spot.path);
    if (spot.line > ready.lines.size())
        return false;
    if (fillMod(ready.lines, ready.codes, spot, out))
        return true;
    if (spot.name == QLatin1String("Self"))
        return fillSelf(ready.funcs, spot, out);
    if (spot.name.at(0).isUpper())
        return false;
    if (skipName(ready.codes.at(spot.line - 1), spot))
        return false;
    return fillLocal(ready.lines, ready.codes, ready.funcs, spot, out);
}
