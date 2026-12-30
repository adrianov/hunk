// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QDir>
#include <QFileInfo>
#include <QMutex>
#include <QPair>

#include <algorithm>

namespace {

QMutex g_mutex;
QString g_root;
QStringList g_files;

bool skipPath(const QString &path)
{
    for (const QString &part : path.split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
        if (langSkipDir(part))
            return true;
    }
    return false;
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

QString hintFile(const QString &name)
{
    const QString tail = name.section(QStringLiteral("::"), -1);
    if (tail.isEmpty() || !tail.at(0).isUpper())
        return {};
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

QString fileStem(const QString &path)
{
    const QString base = QFileInfo(path).fileName();
    const int dot = base.indexOf(QLatin1Char('.'));
    return dot < 0 ? base : base.left(dot);
}

bool sameStem(const QString &stem, const QString &name)
{
    return stem.compare(name, Qt::CaseInsensitive) == 0;
}

int nameScore(const QString &path, const QString &name, const QString &file)
{
    if (path == file || path.endsWith(QLatin1Char('/') + file))
        return 3;
    const QString stem = fileStem(path);
    const QString tail = fileStem(file);
    if (sameStem(stem, tail) || sameStem(stem, name.section(QStringLiteral("::"), -1)))
        return 2;
    return stem.startsWith(tail + QLatin1Char('_'), Qt::CaseInsensitive) ? 1 : 0;
}

QList<QPair<QString, QString>> hintNames(const QStringList &names)
{
    QList<QPair<QString, QString>> hints;
    for (const QString &name : names) {
        const QString file = hintFile(name);
        if (!file.isEmpty())
            hints.append({name, file});
    }
    return hints;
}

void walkNames(const QString &root, const QString &dir, QStringList *paths, int depth)
{
    if (depth > 24)
        return;
    const QDir folder(dir);
    for (const QFileInfo &info : folder.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (info.isDir()) {
            if (!langSkipDir(info.fileName()))
                walkNames(root, info.filePath(), paths, depth + 1);
            continue;
        }
        const QString path = QDir(root).relativeFilePath(info.filePath());
        if (!skipPath(path))
            paths->append(path);
    }
}

bool gitNames(const QString &root, QStringList *paths)
{
    QByteArray raw;
    if (gitBytes(root, {QStringLiteral("ls-files"), QStringLiteral("-z"), QStringLiteral("--cached"),
                        QStringLiteral("--others"), QStringLiteral("--exclude-standard")},
                 {}, &raw)
        != 0)
        return false;
    for (const QByteArray &part : raw.split('\0')) {
        const QString path = QString::fromUtf8(part);
        if (!path.isEmpty() && !path.endsWith(QLatin1Char('/')))
            paths->append(path);
    }
    return true;
}

} // namespace

QStringList langAllFiles(const QString &root)
{
    {
        const QMutexLocker lock(&g_mutex);
        if (g_root == root)
            return g_files;
    }
    QStringList files;
    if (!gitNames(root, &files))
        walkNames(root, root, &files, 0);
    const QMutexLocker lock(&g_mutex);
    g_root = root;
    g_files = files;
    return g_files;
}

QStringList langTreeFiles(const QString &root)
{
    QStringList files = langAllFiles(root);
    files.removeIf([](const QString &path) { return skipPath(path); });
    return files;
}

void langDropFiles()
{
    const QMutexLocker lock(&g_mutex);
    g_root.clear();
    g_files.clear();
}

QStringList langNameHits(const QString &root, const QStringList &names)
{
    const QList<QPair<QString, QString>> hints = hintNames(names);
    if (hints.isEmpty())
        return {};
    QList<QPair<int, QString>> ranked;
    for (const QString &path : langTreeFiles(root)) {
        if (skipPath(path))
            continue;
        int score = 0;
        for (const QPair<QString, QString> &hint : hints)
            score = qMax(score, nameScore(path, hint.first, hint.second));
        if (score > 0)
            ranked.append({score, path});
    }
    std::sort(ranked.begin(), ranked.end(), [](const auto &left, const auto &right) {
        return left.first > right.first;
    });
    QStringList paths;
    for (const auto &item : ranked)
        paths.append(item.second);
    return paths;
}

void langHint(const QString &root, const QStringList &names, QHash<QString, QList<LangDef>> *out)
{
    langNotePaths(root, langNameHits(root, names), names, out, nullptr);
}
