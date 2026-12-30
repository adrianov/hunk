// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include <QCache>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>

namespace {

QMutex g_mutex;

struct CachedFile {
    qint64 mtime = -1;
    QStringList lines;
};

constexpr int kLineKeep = 8;

QCache<QString, CachedFile> g_files(kLineKeep);

void storeLines(const QString &key, qint64 mtime, const QStringList &lines)
{
    auto *cached = new CachedFile;
    cached->mtime = mtime;
    cached->lines = lines;
    const QMutexLocker lock(&g_mutex);
    g_files.insert(key, cached);
}

QString fileKey(const QString &root, const QString &path)
{
    return root + QLatin1Char('\n') + path;
}

qint64 fileMtime(const QString &root, const QString &path)
{
    return QFileInfo(QDir(root).filePath(path)).lastModified().toMSecsSinceEpoch();
}

} // namespace

QStringList linesFor(const QString &root, const QString &path)
{
    const QString key = fileKey(root, path);
    const qint64 mtime = fileMtime(root, path);
    {
        const QMutexLocker lock(&g_mutex);
        const CachedFile *found = g_files.object(key);
        if (found && found->mtime == mtime)
            return found->lines;
    }
    const QStringList lines = readLines(root, path);
    storeLines(key, mtime, lines);
    return lines;
}

void rubyDropOldLines();

void rubyForgetLines()
{
    {
        const QMutexLocker lock(&g_mutex);
        g_files.clear();
    }
    rubyDropOldLines();
}

QStringList readLines(const QString &root, const QString &path)
{
    QFile file(QDir(root).filePath(path));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return rubyLines(QString::fromUtf8(file.readAll()));
}
