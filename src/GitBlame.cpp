// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include "GitDetail.hpp"

#include <QDateTime>
#include <QHash>
#include <QSet>

namespace {

struct BlameMeta {
    QString author;
    QString summary;
    qint64 time = 0;
};

void growLines(BlameFile *file, int line)
{
    if (line >= file->lines.size())
        file->lines.resize(line + 1);
}

void finishNewest(BlameFile *file)
{
    qint64 best = -1;
    QString hash;
    for (int index = 1; index < file->lines.size(); ++index) {
        const BlameLine &line = file->lines.at(index);
        if (line.hash.isEmpty() || line.hash.startsWith(QLatin1String("0000000")))
            continue;
        if (line.time < best)
            continue;
        best = line.time;
        hash = line.hash;
    }
    file->newest = hash;
}

bool headerLine(const QString &row, QString *hash, int *finalLine)
{
    const QStringList parts = row.split(QLatin1Char(' '));
    if (parts.size() < 3 || parts.at(0).size() < 16)
        return false;
    bool ok = false;
    const int line = parts.at(2).toInt(&ok);
    if (!ok)
        return false;
    *hash = parts.at(0);
    *finalLine = line;
    return true;
}

bool takeMeta(const QString &row, const QString &hash, QHash<QString, BlameMeta> *meta)
{
    if (row.startsWith(QLatin1String("author "))) {
        (*meta)[hash].author = row.mid(7);
        return true;
    }
    if (row.startsWith(QLatin1String("author-time "))) {
        (*meta)[hash].time = row.mid(12).toLongLong();
        return true;
    }
    if (row.startsWith(QLatin1String("summary "))) {
        (*meta)[hash].summary = row.mid(8);
        return true;
    }
    return false;
}

void takeLine(BlameFile *file, const QHash<QString, BlameMeta> &meta, const QString &hash, int finalLine)
{
    if (finalLine <= 0 || hash.isEmpty())
        return;
    const BlameMeta info = meta.value(hash);
    growLines(file, finalLine);
    file->lines[finalLine] = BlameLine{hash, info.author, info.summary, info.time, {}, false, 0};
}

} // namespace

BlameFile parseBlame(const QString &porcelain)
{
    BlameFile file;
    QHash<QString, BlameMeta> meta;
    QString hash;
    int finalLine = 0;
    for (const QString &row : porcelain.split(QLatin1Char('\n'))) {
        if (row.startsWith(QLatin1Char('\t'))) {
            takeLine(&file, meta, hash, finalLine);
            continue;
        }
        if (takeMeta(row, hash, &meta))
            continue;
        if (headerLine(row, &hash, &finalLine) && !meta.contains(hash))
            meta.insert(hash, {});
    }
    finishNewest(&file);
    return file;
}

BlameFile loadBlame(const QString &root, const QString &path)
{
    if (root.isEmpty() || path.isEmpty() || path == QLatin1String("/dev/null"))
        return {};
    const GitCmd blamed = runGit(root, {QStringLiteral("blame"), QStringLiteral("--porcelain"), QStringLiteral("--"),
                                        path});
    if (blamed.code != 0)
        return {};
    return parseBlame(blamed.out);
}

QString blameLabel(const BlameLine &line, bool newest)
{
    if (line.hash.isEmpty())
        return {};
    const QString date = QDateTime::fromSecsSinceEpoch(line.time).toString(QStringLiteral("dd.MM.yy"));
    QString label = date + QLatin1Char(' ') + line.author;
    if (newest)
        label += QStringLiteral(" *");
    return label;
}

int tonePick(const QString &hash, const QSet<int> &used)
{
    if (used.isEmpty())
        return int(qHash(hash) % kBlameTones);
    return (*used.constBegin() + kBlameTones / 2) % kBlameTones;
}

int freeTone(const QString &hash, const QSet<int> &used)
{
    if (hash.startsWith(QLatin1String("0000000")))
        return 2;
    const int pick = tonePick(hash, used);
    for (int step = 0; step < kBlameTones; ++step) {
        const int tone = (pick + step) % kBlameTones;
        if (tone != 2 && !used.contains(tone))
            return tone;
    }
    return 0;
}

void noteBeside(QHash<QString, QSet<QString>> *beside, QStringList *order, QString *prev, const QString &hash)
{
    if (hash.isEmpty())
        return;
    if (!beside->contains(hash)) {
        beside->insert(hash, {});
        order->append(hash);
    }
    if (prev->isEmpty() || *prev == hash) {
        *prev = hash;
        return;
    }
    (*beside)[hash].insert(*prev);
    (*beside)[*prev].insert(hash);
    *prev = hash;
}

QSet<int> usedTones(const QSet<QString> &near, const QHash<QString, int> &tone)
{
    QSet<int> used;
    for (const QString &hash : near) {
        const auto known = tone.constFind(hash);
        if (known != tone.cend())
            used.insert(*known);
    }
    return used;
}

void fillBlameTones(BlameFile *file)
{
    QHash<QString, QSet<QString>> beside;
    QStringList order;
    QString prev;
    for (int index = 1; index < file->lines.size(); ++index)
        noteBeside(&beside, &order, &prev, file->lines.at(index).hash);
    QHash<QString, int> tone;
    for (const QString &hash : order)
        tone.insert(hash, freeTone(hash, usedTones(beside.value(hash), tone)));
    for (int index = 1; index < file->lines.size(); ++index)
        file->lines[index].tone = tone.value(file->lines.at(index).hash);
}

void fillBlameLabels(BlameFile *file)
{
    if (!file)
        return;
    for (int index = 1; index < file->lines.size(); ++index) {
        BlameLine &line = file->lines[index];
        if (line.hash.isEmpty()) {
            line.label.clear();
            line.newest = false;
            continue;
        }
        line.newest = line.hash == file->newest;
        line.label = blameLabel(line, line.newest);
    }
    fillBlameTones(file);
}
