// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include "LangTune.hpp"

namespace {

QString camelWord(const QString &word)
{
    QString out;
    bool upper = true;
    for (const QChar ch : word) {
        if (ch == QLatin1Char('_') || ch == QLatin1Char('@')) {
            upper = true;
            continue;
        }
        out += upper ? ch.toUpper() : ch.toLower();
        upper = false;
    }
    return out;
}

bool snakeBreak(const QString &word, int i)
{
    if (i == 0 || !word.at(i).isUpper())
        return false;
    const QChar prev = word.at(i - 1);
    if (prev.isLower() || prev.isDigit())
        return true;
    return i + 1 < word.size() && prev.isUpper() && word.at(i + 1).isLower();
}

QString snakeFile(const QString &camel)
{
    QString out;
    for (int i = 0; i < camel.size(); ++i) {
        if (snakeBreak(camel, i))
            out += QLatin1Char('_');
        out += camel.at(i).toLower();
    }
    return out + QStringLiteral(".rb");
}

bool fileFits(const QString &path, const QString &file)
{
    return path == file || path.endsWith(QLatin1Char('/') + file);
}

QList<LangDef> looseHits(const QList<LangDef> &hits, const QString &receiver)
{
    const QString camel = camelWord(receiver);
    const QString file = snakeFile(camel);
    QList<LangDef> owned;
    QList<LangDef> paths;
    for (const LangDef &def : hits) {
        if (rubyOwns(def.owner, camel))
            owned.append(def);
        else if (fileFits(def.path, file))
            paths.append(def);
    }
    if (!owned.isEmpty())
        return owned;
    return paths.isEmpty() && receiver.startsWith(QLatin1Char('@')) ? hits : paths;
}

QList<LangDef> mixedHits(const QList<LangDef> &hits, const LangSpot &spot)
{
    const QString type = camelWord(spot.receiver);
    if (type.isEmpty() || !type.at(0).isUpper())
        return {};
    langEnsure(spot.root, type);
    QList<LangDef> mixed;
    for (const QString &mod : rubyMixed(type)) {
        for (const LangDef &def : hits) {
            if (rubyOwns(def.owner, mod))
                mixed.append(def);
        }
    }
    return mixed;
}

LangDef pickCall(const QList<LangDef> &defs, const QString &path)
{
    QList<LangDef> selves;
    for (const LangDef &def : defs) {
        if (def.signature.contains(QLatin1String("def self.")))
            selves.append(def);
    }
    return langPick(selves.isEmpty() ? defs : selves, path);
}

} // namespace

// online_order.foo opens foo on OnlineOrder, or on a module that class includes.
LangDef rubyLooseDef(const QList<LangDef> &hits, const LangSpot &spot)
{
    const QList<LangDef> loose = looseHits(hits, spot.receiver);
    return pickCall(loose.isEmpty() ? mixedHits(hits, spot) : loose, spot.path);
}
