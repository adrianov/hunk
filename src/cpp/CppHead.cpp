// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

#include "LangTune.hpp"
#include "RubyDetail.hpp"
#include "SyntaxRule.hpp"

#include <QDir>
#include <QFileInfo>
#include <QMutex>
#include <QSet>

namespace {

QMutex g_mutex;
QString g_root;
QStringList g_files;
bool g_ready = false;

QString underRoot(const QString &root, const QString &full)
{
    const QFileInfo info(full);
    if (!info.isFile())
        return {};
    const QString rel = QDir(root).relativeFilePath(info.absoluteFilePath());
    if (rel.startsWith(QLatin1String("../")) || QDir::isAbsolutePath(rel))
        return {};
    return rel;
}

bool skipDir(const QString &name)
{
    for (const char *const *item = langSkipDirs(); *item; ++item) {
        if (name == QLatin1String(*item))
            return true;
    }
    return false;
}

bool pathMatch(const QString &rel, const QString &inc)
{
    return rel == inc || rel.endsWith(QLatin1Char('/') + inc);
}

void collectFiles(const QString &root, const QString &dir, QStringList *out, int depth)
{
    if (depth > 24)
        return;
    const QDir folder(dir);
    for (const QFileInfo &info : folder.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        if (info.isDir()) {
            if (!skipDir(info.fileName()))
                collectFiles(root, info.filePath(), out, depth + 1);
            continue;
        }
        const QString rel = QDir(root).relativeFilePath(info.absoluteFilePath());
        if (langFor(rel) == Lang::Cpp)
            out->append(rel);
    }
}

bool projectInc(const QString &inc)
{
    return inc.contains(QLatin1Char('/')) || inc.contains(QLatin1Char('.'));
}

QString localHead(const QString &root, const QString &from, const QString &inc)
{
    const QString beside = underRoot(root, QFileInfo(QDir(root).filePath(from)).dir().filePath(inc));
    return beside.isEmpty() ? underRoot(root, QDir(root).filePath(inc)) : beside;
}

const char *const *pairExts(const QString &path)
{
    static const char *src[] = {".cpp", ".cxx", ".cc", ".c", nullptr};
    static const char *hdr[] = {".hpp", ".h", ".hh", nullptr};
    if (path.endsWith(QLatin1String(".hpp")) || path.endsWith(QLatin1String(".hh")) || path.endsWith(QLatin1String(".h")))
        return src;
    return hdr;
}

void ensureFiles(const QString &root)
{
    {
        const QMutexLocker lock(&g_mutex);
        if (g_ready && g_root == root)
            return;
    }
    QStringList files;
    collectFiles(root, root, &files, 0);
    const QMutexLocker lock(&g_mutex);
    g_root = root;
    g_files = files;
    g_ready = true;
}

QString findInc(const QString &root, const QString &inc)
{
    ensureFiles(root);
    const QMutexLocker lock(&g_mutex);
    for (const QString &path : g_files) {
        if (pathMatch(path, inc))
            return path;
    }
    return {};
}

} // namespace

void cppHeadReset(int)
{
    const QMutexLocker lock(&g_mutex);
    g_ready = false;
    g_root.clear();
    g_files.clear();
}

QString cppHeadPath(const QString &root, const QString &from, const QString &inc)
{
    if (inc.isEmpty())
        return {};
    const QString local = localHead(root, from, inc);
    if (!local.isEmpty() || !projectInc(inc))
        return local;
    return findInc(root, inc);
}

QString cppPairPath(const QString &root, const QString &path)
{
    const QString stem = QFileInfo(path).completeBaseName();
    for (const char *const *ext = pairExts(path); *ext; ++ext) {
        const QString found = cppHeadPath(root, path, stem + QLatin1String(*ext));
        if (!found.isEmpty())
            return found;
    }
    return {};
}

LangDef cppFollowInc(const QString &root, const QString &start, const QString &name)
{
    QStringList queue{start};
    QSet<QString> seen{start};
    while (!queue.isEmpty()) {
        const QString path = queue.takeFirst();
        const QStringList lines = linesFor(root, path);
        if (path != start) {
            const LangDef hit = cppIncAt(lines, path, name, 0);
            if (hit.found())
                return hit;
        }
        for (const QString &line : lines) {
            const QString next = cppHeadPath(root, path, cppIncPath(line));
            if (next.isEmpty() || seen.contains(next))
                continue;
            seen.insert(next);
            queue.append(next);
        }
    }
    return {};
}
