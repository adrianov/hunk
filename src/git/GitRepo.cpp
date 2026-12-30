// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitRepo.hpp"

#include "GitDetail.hpp"

#include <QFutureWatcher>
#include <QtConcurrent>

GitRepo::GitRepo(QObject *parent)
    : QObject(parent)
{
}

void GitRepo::load(const QString &startPath, DiffMode mode, const QString &baseRef, const QString &headRef,
                   const QString &stamp, bool quiet, bool listIgnored, bool follow, bool pick,
                   const QList<FileDiff> &prior)
{
    const int token = ++generation;
    auto *watcher = new QFutureWatcher<GitResult>(this);
    connect(watcher, &QFutureWatcher<GitResult>::finished, this, [this, watcher, token]() {
        const GitResult result = watcher->result();
        watcher->deleteLater();
        if (token != generation)
            return;
        emit ready(result);
    });
    // Quiet reloads and superseded loads stay silent; the stages queue to the
    // GUI thread in order, ahead of the finished event of the same load.
    const GitProgress report = [this, token, quiet](const QString &text) {
        if (quiet || token != generation)
            return;
        QMetaObject::invokeMethod(this, [this, text] { emit progress(text); }, Qt::QueuedConnection);
    };
    watcher->setFuture(QtConcurrent::run([startPath, mode, baseRef, headRef, stamp, quiet, listIgnored, follow,
                                          pick, prior, report]() {
        return loadGit(startPath, mode, baseRef, headRef, stamp, quiet, listIgnored, follow, pick, prior, report);
    }));
}
