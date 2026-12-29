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
    const Seek role = langBeginSeek(root, name, &ticket);
    if (role == Seek::Walk && langGui())
        startDrain(root, ticket);
    else if (role == Seek::Walk)
        langDrain(root, ticket);
    else if (role == Seek::Wait && !langGui())
        waitSought(root, name, ticket);
}
