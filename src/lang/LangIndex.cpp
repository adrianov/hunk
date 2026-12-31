// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QHash>
#include <QMetaObject>
#include <QMutex>
#include <QPointer>
#include <QSet>
#include <QWaitCondition>

namespace {

QMutex g_mutex;
QWaitCondition g_done;
QString g_cached;
QString g_base;
int g_ticket = 0;
QHash<QString, QList<LangDef>> g_names;
QHash<QString, QList<LangDef>> g_uses;
QSet<QString> g_sought;
QSet<QString> g_pending;
bool g_walking = false;

void dropNames()
{
    g_names.clear();
    g_uses.clear();
    g_sought.clear();
    g_pending.clear();
    langDropOld();
    langDropFiles();
    langDropHere();
    g_walking = false;
    langReset(++g_ticket);
    g_done.wakeAll();
}

Seek beginSeek(const QString &root, const QString &name, int *ticket)
{
    if (g_cached != root || g_sought.contains(name))
        return Seek::Done;
    g_pending.insert(name);
    *ticket = g_ticket;
    if (g_walking)
        return Seek::Wait;
    g_walking = true;
    return Seek::Walk;
}

QStringList takePending(const QString &root, int ticket)
{
    if (g_ticket != ticket || g_cached != root) {
        g_done.wakeAll();
        return {};
    }
    if (g_pending.isEmpty()) {
        g_walking = false;
        g_done.wakeAll();
        return {};
    }
    const QStringList names(g_pending.cbegin(), g_pending.cend());
    g_pending.clear();
    return names;
}

bool storePending(const QString &root, int ticket, const QStringList &names,
                  const QHash<QString, QList<LangDef>> &found, const QHash<QString, QList<LangDef>> &uses)
{
    if (g_ticket != ticket || g_cached != root) {
        g_done.wakeAll();
        return false;
    }
    for (const QString &name : names) {
        g_names.insert(name, found.value(name));
        g_uses.insert(name, uses.value(name));
        g_sought.insert(name);
    }
    g_done.wakeAll();
    return true;
}

} // namespace

void langKeepHint(const QString &root, const QHash<QString, QList<LangDef>> &found)
{
    const QMutexLocker lock(&g_mutex);
    if (g_cached != root)
        return;
    for (auto it = found.cbegin(); it != found.cend(); ++it) {
        if (!it.value().isEmpty() && g_names.value(it.key()).isEmpty())
            g_names.insert(it.key(), it.value());
    }
}

bool langBusy()
{
    const QMutexLocker lock(&g_mutex);
    return g_walking || !g_pending.isEmpty() || langOldBusy();
}

Seek langBeginSeek(const QString &root, const QString &name, int *ticket)
{
    const QMutexLocker lock(&g_mutex);
    return beginSeek(root, name, ticket);
}

void warmLang(const QString &root, QPointer<QObject> watch, std::function<void()> done)
{
    {
        const QMutexLocker lock(&g_mutex);
        if (g_cached != root) {
            g_cached = root;
            g_base.clear();
            dropNames();
        }
    }
    QObject *target = watch.data();
    if (!target || !done)
        return;
    QMetaObject::invokeMethod(target, [done = std::move(done)] { done(); }, Qt::QueuedConnection);
}

void forgetLang()
{
    const QMutexLocker lock(&g_mutex);
    dropNames();
}

void langBase(const QString &rev)
{
    const QMutexLocker lock(&g_mutex);
    g_base = rev;
}

QString langRev()
{
    const QMutexLocker lock(&g_mutex);
    return g_base;
}

int langTicket()
{
    const QMutexLocker lock(&g_mutex);
    return g_ticket;
}

void refreshLang(const QString &rev)
{
    const QMutexLocker lock(&g_mutex);
    g_base = rev;
    dropNames();
}

bool langCached(const QString &root)
{
    const QMutexLocker lock(&g_mutex);
    return g_cached == root;
}

QList<LangDef> langHits(const QString &root, const QString &name, Lang lang)
{
    const QMutexLocker lock(&g_mutex);
    if (g_cached != root)
        return {};
    QList<LangDef> hits;
    for (const LangDef &def : g_names.value(name)) {
        if (sameNavLang(lang, def.path))
            hits.append(def);
    }
    return hits;
}

QList<LangDef> langUses(const QString &root, const QString &name)
{
    const QMutexLocker lock(&g_mutex);
    if (g_cached != root)
        return {};
    return g_uses.value(name);
}

bool langSought(const QString &root, const QString &name)
{
    const QMutexLocker lock(&g_mutex);
    return g_cached == root && g_sought.contains(name);
}

void waitSought(const QString &root, const QString &name, int ticket)
{
    const QMutexLocker lock(&g_mutex);
    while (g_ticket == ticket && g_cached == root && !g_sought.contains(name))
        g_done.wait(&g_mutex);
}

void stampPrior(QList<LangDef> *defs)
{
    for (LangDef &def : *defs)
        def.prior = true;
}

void keepPrior(const QString &name, QHash<QString, QList<LangDef>> *old, QHash<QString, QList<LangDef>> *into)
{
    if (!into->value(name).isEmpty())
        return;
    QList<LangDef> defs = old->value(name);
    if (defs.isEmpty())
        return;
    stampPrior(&defs);
    into->insert(name, defs);
}

void addPrior(const QString &root, const QStringList &names, QHash<QString, QList<LangDef>> *found,
              QHash<QString, QList<LangDef>> *uses)
{
    QStringList missing;
    for (const QString &name : names) {
        if (found->value(name).isEmpty())
            missing.append(name);
    }
    const int ticket = langTicket();
    const QString rev = langRev();
    if (rev.isEmpty() || missing.isEmpty())
        return;
    QHash<QString, QList<LangDef>> oldFound;
    QHash<QString, QList<LangDef>> oldUses;
    langWalkRev(root, rev, missing, &oldFound, &oldUses);
    for (const QString &name : missing) {
        keepPrior(name, &oldFound, found);
        keepPrior(name, &oldUses, uses);
    }
    langStoreOld(missing, oldFound, oldUses, ticket, rev);
}

void langDrain(const QString &root, int ticket)
{
    while (true) {
        QStringList names;
        {
            const QMutexLocker lock(&g_mutex);
            names = takePending(root, ticket);
        }
        if (names.isEmpty()) {
            langReady();
            return;
        }
        QHash<QString, QList<LangDef>> hint;
        langHint(root, names, &hint);
        langKeepHint(root, hint);
        langReady();
        QHash<QString, QList<LangDef>> found;
        QHash<QString, QList<LangDef>> uses;
        langWalk(root, names, &found, &uses);
        addPrior(root, names, &found, &uses);
        const QMutexLocker lock(&g_mutex);
        if (!storePending(root, ticket, names, found, uses)) {
            langReady();
            return;
        }
    }
}
