// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QAtomicInt>
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QRunnable>
#include <QString>
#include <QThread>
#include <QThreadPool>
#include <QVector>

#include <cstring>

namespace {

void addPat(QStringList *args, const QString &pat)
{
    if (!pat.isEmpty())
        *args << QStringLiteral("-e") << pat;
}

bool wordByte(unsigned char ch)
{
    return ch >= 0x80 || (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')
        || ch == '_';
}

bool wordHit(const QByteArray &text, qsizetype at, qsizetype len)
{
    const bool left = at == 0 || !wordByte(static_cast<unsigned char>(text.at(at - 1)));
    const bool right = at + len >= text.size() || !wordByte(static_cast<unsigned char>(text.at(at + len)));
    return left && right;
}

bool hasNeedle(const QByteArray &text, const QByteArray &needle, bool word)
{
    qsizetype from = 0;
    while (from < text.size()) {
        const qsizetype at = text.indexOf(needle, from);
        if (at < 0)
            return false;
        if (!word || wordHit(text, at, needle.size()))
            return true;
        from = at + 1;
    }
    return false;
}

bool foldHit(const QByteArray &text, const QList<QByteArray> &needles)
{
    const QString hay = QString::fromUtf8(text);
    for (const QByteArray &needle : needles) {
        if (hay.contains(QString::fromUtf8(needle), Qt::CaseInsensitive))
            return true;
    }
    return false;
}

bool textHit(const QByteArray &text, const QList<QByteArray> &needles, bool word, bool fold)
{
    if (fold)
        return foldHit(text, needles);
    for (const QByteArray &needle : needles) {
        if (hasNeedle(text, needle, word))
            return true;
    }
    return false;
}

QByteArray fileBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const qint64 size = file.size();
    if (size <= 0)
        return {};
    if (uchar *map = file.map(0, size))
        return QByteArray(reinterpret_cast<const char *>(map), qsizetype(size));
    return file.readAll();
}

bool fileHit(const QString &path, const QList<QByteArray> &needles, bool word, bool fold)
{
    const QByteArray text = fileBytes(path);
    if (text.isEmpty())
        return false;
    const qsizetype head = text.size() < 8192 ? text.size() : 8192;
    if (std::memchr(text.constData(), 0, size_t(head)))
        return false;
    return textHit(text, needles, word, fold);
}

void scanFiles(const QString &root, const QStringList &files, const QList<QByteArray> &needles, bool word, bool fold,
               QVector<char> *hit)
{
    QAtomicInt next{0};
    QThreadPool pool;
    pool.setMaxThreadCount(qMax(1, QThread::idealThreadCount()));
    for (int i = 0; i < pool.maxThreadCount(); ++i) {
        pool.start(QRunnable::create([&, root, files, needles, word, fold, hit] {
            while (true) {
                const int at = next.fetchAndAddRelaxed(1);
                if (at >= files.size())
                    return;
                if (fileHit(QDir(root).filePath(files.at(at)), needles, word, fold))
                    (*hit)[at] = 1;
            }
        }));
    }
    pool.waitForDone();
}

QStringList workNeedles(const QStringList &names)
{
    QStringList needles;
    for (const QString &name : names) {
        if (!name.isEmpty())
            needles.append(name);
        const QString stem = langPredStem(name);
        if (!stem.isEmpty())
            needles.append(stem);
        const int cut = name.lastIndexOf(QLatin1String("::"));
        if (cut >= 0)
            needles.append(name.mid(cut + 2));
    }
    needles.append(QStringLiteral("define_method"));
    needles.removeDuplicates();
    return needles;
}

QList<QByteArray> needleBytes(const QStringList &needles)
{
    QList<QByteArray> bytes;
    for (const QString &needle : needles) {
        if (!needle.isEmpty())
            bytes.append(needle.toUtf8());
    }
    return bytes;
}

} // namespace

void langAddGrep(QStringList *args, const QString &name)
{
    addPat(args, name);
    addPat(args, langPredStem(name));
    const int cut = name.lastIndexOf(QLatin1String("::"));
    if (cut >= 0)
        addPat(args, name.mid(cut + 2));
}

QStringList langFindFiles(const QString &root, const QStringList &files, const QStringList &needles, bool word, bool fold)
{
    const QList<QByteArray> bytes = needleBytes(needles);
    if (root.isEmpty() || files.isEmpty() || bytes.isEmpty())
        return {};
    QVector<char> hit(files.size(), 0);
    scanFiles(root, files, bytes, word, fold, &hit);
    QStringList paths;
    for (int i = 0; i < files.size(); ++i) {
        if (hit.at(i))
            paths.append(files.at(i));
    }
    return paths;
}

QStringList langFind(const QString &root, const QStringList &needles, bool word, bool fold)
{
    return langFindFiles(root, langTreeFiles(root), needles, word, fold);
}

bool workHits(const QString &root, const QStringList &names, QStringList *paths)
{
    if (root.isEmpty() || names.isEmpty() || !paths)
        return false;
    *paths = langFind(root, workNeedles(names), true, false);
    return true;
}
