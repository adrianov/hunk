// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QHash>
#include <QMutex>
#include <QSet>

namespace {

QMutex g_mutex;
QHash<QString, QList<LangDef>> g_names;
QHash<QString, QList<LangDef>> g_uses;
QSet<QString> g_sought;

} // namespace

void langDropOld()
{
    const QMutexLocker lock(&g_mutex);
    g_names.clear();
    g_uses.clear();
    g_sought.clear();
}

void langStoreOld(const QStringList &names, const QHash<QString, QList<LangDef>> &found,
                  const QHash<QString, QList<LangDef>> &uses, int ticket, const QString &rev)
{
    if (langTicket() != ticket || langRev() != rev)
        return;
    const QMutexLocker lock(&g_mutex);
    for (const QString &name : names) {
        g_names.insert(name, found.value(name));
        g_uses.insert(name, uses.value(name));
        g_sought.insert(name);
    }
}

QList<LangDef> langOldHits(const QString &root, const QString &name, Lang lang)
{
    if (!langCached(root))
        return {};
    const QMutexLocker lock(&g_mutex);
    QList<LangDef> hits;
    for (const LangDef &def : g_names.value(name)) {
        if (langFor(def.path) == lang)
            hits.append(def);
    }
    return hits;
}

QList<LangDef> langOldUses(const QString &root, const QString &name)
{
    if (!langCached(root))
        return {};
    const QMutexLocker lock(&g_mutex);
    return g_uses.value(name);
}

bool langOldSought(const QString &root, const QString &name)
{
    if (!langCached(root))
        return false;
    if (langRev().isEmpty())
        return true;
    const QMutexLocker lock(&g_mutex);
    return g_sought.contains(name);
}

bool langReadyFor(const QString &root, const QString &name, bool fromOld)
{
    return langSought(root, name) && (!fromOld || langOldSought(root, name));
}

QList<LangDef> langHitsFor(const LangSpot &spot, Lang lang)
{
    return langOldSpot(spot) ? langOldHits(spot.root, spot.name, lang) : langHits(spot.root, spot.name, lang);
}

QList<LangDef> langUsesFor(const LangSpot &spot)
{
    return langOldSpot(spot) ? langOldUses(spot.root, spot.name) : langUses(spot.root, spot.name);
}

void langEnsureOld(const QString &root, const QString &name)
{
    const int ticket = langTicket();
    const QString rev = langRev();
    if (!langCached(root) || rev.isEmpty() || name.isEmpty() || langOldSought(root, name))
        return;
    QHash<QString, QList<LangDef>> found;
    QHash<QString, QList<LangDef>> uses;
    langWalkRev(root, rev, {name}, &found, &uses);
    langStoreOld({name}, found, uses, ticket, rev);
}
