// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// Definitions and uses from the hovered file, before the repository search finishes.

#include "LangTune.hpp"

#include <QFileInfo>
#include <QHash>
#include <QMutex>

namespace {

struct HereHit {
    QString stamp;
    QList<LangDef> names;
    QList<LangDef> uses;
};

QMutex g_mutex;
QHash<QString, HereHit> g_here;

QString hereKey(const LangSpot &spot)
{
    return spot.root + QLatin1Char('\n') + spot.path + QLatin1Char('\n') + spot.name
        + QLatin1Char('\n') + (spot.old ? QLatin1Char('1') : QLatin1Char('0'));
}

QString hereStamp(const LangSpot &spot)
{
    if (spot.old && !langRev().isEmpty())
        return langRev();
    return QString::number(QFileInfo(spot.root + QLatin1Char('/') + spot.path).lastModified().toMSecsSinceEpoch());
}

HereHit loadHere(const LangSpot &spot)
{
    QHash<QString, QList<LangDef>> names;
    QHash<QString, QList<LangDef>> uses;
    langNoteFile(spot.root, spot.path, spot.old, QStringList{spot.name}, &names, &uses);
    HereHit hit;
    hit.stamp = hereStamp(spot);
    hit.names = names.value(spot.name);
    hit.uses = uses.value(spot.name);
    return hit;
}

HereHit hereHit(const LangSpot &spot)
{
    const QString key = hereKey(spot);
    const QString stamp = hereStamp(spot);
    {
        const QMutexLocker lock(&g_mutex);
        const HereHit found = g_here.value(key);
        if (found.stamp == stamp)
            return found;
    }
    const HereHit hit = loadHere(spot);
    const QMutexLocker lock(&g_mutex);
    g_here.insert(key, hit);
    return hit;
}

} // namespace

void langDropHere()
{
    const QMutexLocker lock(&g_mutex);
    g_here.clear();
}

QList<LangDef> langHereHits(const LangSpot &spot, Lang lang)
{
    if (spot.root.isEmpty() || spot.path.isEmpty() || spot.name.isEmpty())
        return {};
    QList<LangDef> hits;
    for (const LangDef &def : hereHit(spot).names) {
        if (sameNavLang(lang, def.path))
            hits.append(def);
    }
    return hits;
}

QList<LangDef> langHereUses(const LangSpot &spot)
{
    if (spot.root.isEmpty() || spot.path.isEmpty() || spot.name.isEmpty())
        return {};
    return hereHit(spot).uses;
}
