// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDef.hpp"

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

bool classReceiver(const QString &name)
{
    return !name.isEmpty() && name.at(0).isUpper();
}

bool methodHit(const LangDef &hit)
{
    QString name;
    const QString line = hit.signature.section(QLatin1Char('\n'), 0, 0);
    return rubyDefName(line, &name) || line.contains(QLatin1String("define_method"));
}

// A real def or define_method wins over a boolean field that only generates name?.
QList<LangDef> methodHits(const QList<LangDef> &hits)
{
    QList<LangDef> defs;
    for (const LangDef &hit : hits) {
        if (methodHit(hit))
            defs.append(hit);
    }
    return defs.isEmpty() ? hits : defs;
}

} // namespace

bool rubyOwns(const QString &owner, const QString &name)
{
    if (owner.isEmpty() || name.isEmpty())
        return false;
    if (owner == name || owner.endsWith(QStringLiteral("::") + name))
        return true;
    return name.endsWith(QStringLiteral("::") + owner);
}

namespace {

QList<LangDef> ownedHits(const QList<LangDef> &hits, const QString &receiver)
{
    QList<LangDef> owned;
    for (const LangDef &def : hits) {
        if (rubyOwns(def.owner, receiver))
            owned.append(def);
    }
    return owned;
}

LangDef selfCall(const QList<LangDef> &defs, const QString &path)
{
    QList<LangDef> selves;
    for (const LangDef &def : defs) {
        if (def.signature.contains(QLatin1String("def self.")))
            selves.append(def);
    }
    return langPick(selves.isEmpty() ? defs : selves, path);
}

// Scope or method defined on a module this class includes, such as scope :open_ones.
LangDef mixedCall(const QList<LangDef> &hits, const LangSpot &spot)
{
    langEnsure(spot.root, spot.receiver);
    QList<LangDef> mixed;
    for (const QString &mod : rubyMixed(spot.receiver))
        mixed += ownedHits(hits, mod);
    return selfCall(mixed, spot.path);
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

QString snakeWord(const QString &word)
{
    QString out;
    for (int i = 0; i < word.size(); ++i) {
        if (snakeBreak(word, i))
            out += QLatin1Char('_');
        out += word.at(i).toLower();
    }
    return out;
}

QString modelFile(const QString &name)
{
    QString file;
    for (const QString &part : name.split(QStringLiteral("::"))) {
        if (part.isEmpty())
            continue;
        if (!file.isEmpty())
            file += QLatin1Char('/');
        file += snakeWord(part);
    }
    return file + QStringLiteral(".rb");
}

bool typeLine(const QString &signature)
{
    const QString line = signature.trimmed();
    return line.startsWith(QLatin1String("class ")) || line.startsWith(QLatin1String("module "));
}

bool fileFits(const QString &path, const QString &file)
{
    return path == file || path.endsWith(QLatin1Char('/') + file);
}

bool underModels(const QString &path)
{
    return path.startsWith(QLatin1String("app/models/")) || path.contains(QLatin1String("/app/models/"));
}

int modelScore(const LangDef &def, const QString &file)
{
    if (!typeLine(def.signature) || !underModels(def.path) || !fileFits(def.path, file))
        return 0;
    const QString canonical = QStringLiteral("app/models/") + file;
    int score = 2;
    if (def.path == canonical || def.path.endsWith(QLatin1Char('/') + canonical))
        score += 3;
    if (def.signature.contains(QLatin1Char('<')))
        ++score;
    return score;
}

LangDef rubyModel(const QList<LangDef> &defs, const QString &name)
{
    const QString file = modelFile(name);
    LangDef best;
    int bestScore = 0;
    int ties = 0;
    for (const LangDef &def : defs) {
        const int score = modelScore(def, file);
        if (score == 0 || score < bestScore)
            continue;
        if (score == bestScore) {
            ++ties;
            continue;
        }
        best = def;
        bestScore = score;
        ties = 1;
    }
    return ties == 1 ? best : LangDef();
}

} // namespace

LangDef rubyChoose(const QList<LangDef> &hits, const LangSpot &spot)
{
    const QList<LangDef> use = methodHits(hits);
    if (classReceiver(spot.name)) {
        const LangDef model = rubyModel(use, spot.name);
        if (model.found())
            return model;
    }
    if (spot.receiver.contains(QLatin1Char('.')))
        return rubyChain(use, spot);
    if (classReceiver(spot.receiver)) {
        const QList<LangDef> owned = ownedHits(use, spot.receiver);
        return owned.isEmpty() ? mixedCall(use, spot) : selfCall(owned, spot.path);
    }
    if (spot.receiver.isEmpty())
        return rubyViewPick(use, spot.path);
    return rubyLooseDef(use, spot);
}

