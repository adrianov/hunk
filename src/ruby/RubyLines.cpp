// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include "LangTune.hpp"

#include <QCache>
#include <QMutex>

namespace {

QMutex g_mutex;
QCache<QString, QStringList> g_old(8);

bool oldHit(const QString &key, QStringList *lines)
{
    const QMutexLocker lock(&g_mutex);
    const QStringList *found = g_old.object(key);
    if (!found)
        return false;
    *lines = *found;
    return true;
}

void storeOld(const QString &key, const QStringList &lines)
{
    const QMutexLocker lock(&g_mutex);
    g_old.insert(key, new QStringList(lines));
}

QStringList oldLines(const QString &root, const QString &path)
{
    const QString rev = langRev();
    if (rev.isEmpty())
        return linesFor(root, path);
    const QString key = root + QLatin1Char('\n') + rev + QLatin1Char('\n') + path;
    QStringList lines;
    if (oldHit(key, &lines))
        return lines;
    lines = rubyLines(revText(root, rev, path));
    storeOld(key, lines);
    return lines;
}

} // namespace

QStringList linesFor(const QString &root, const QString &path, bool old)
{
    return old ? oldLines(root, path) : linesFor(root, path);
}

QStringList linesFor(const LangSpot &spot)
{
    return linesFor(spot.root, spot.path, spot.old);
}

void rubyDropOldLines()
{
    const QMutexLocker lock(&g_mutex);
    g_old.clear();
}
