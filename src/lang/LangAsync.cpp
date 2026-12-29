// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QCoreApplication>
#include <QMetaObject>
#include <QMutex>
#include <QPointer>
#include <QThread>
#include <QThreadPool>

namespace {

QMutex g_mutex;
bool g_async = false;
QPointer<QObject> g_watch;

constexpr int kWalk = 1;
constexpr int kWait = 2;

void startDrain(const QString &root, int ticket)
{
    QThreadPool::globalInstance()->start([root, ticket] { langDrain(root, ticket); });
}

} // namespace

void langAsync(QObject *watch)
{
    const QMutexLocker lock(&g_mutex);
    g_async = watch != nullptr;
    g_watch = watch;
}

bool langGui()
{
    QCoreApplication *app = QCoreApplication::instance();
    const QMutexLocker lock(&g_mutex);
    return g_async && app && QThread::currentThread() == app->thread();
}

void langReady()
{
    QObject *watch = nullptr;
    {
        const QMutexLocker lock(&g_mutex);
        watch = g_watch.data();
    }
    if (watch && watch->metaObject()->indexOfMethod("indexReady()") >= 0)
        QMetaObject::invokeMethod(watch, "indexReady", Qt::QueuedConnection);
}

// One walk drains every name queued for this root. A root change drops that batch.
void langEnsure(const QString &root, const QString &name)
{
    if (root.isEmpty() || name.isEmpty())
        return;
    int ticket = 0;
    const int role = langBeginSeek(root, name, &ticket);
    if (role == kWalk && langGui())
        startDrain(root, ticket);
    else if (role == kWalk)
        langDrain(root, ticket);
    else if (role == kWait && !langGui())
        waitSought(root, name, ticket);
}
