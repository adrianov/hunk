// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include <QHash>
#include <QSet>

namespace {

int spareTone(const QString &hash, const QSet<int> &used)
{
    if (hash.startsWith(QLatin1String("0000000")))
        return 2;
    const int base = used.isEmpty() ? int(qHash(hash) % kBlameTones) : *used.constBegin();
    for (int step = 0; step < kBlameTones; ++step) {
        const int tone = (base + kBlameTones / 2 + step) % kBlameTones;
        if (tone != 2 && !used.contains(tone))
            return tone;
    }
    return 0;
}

void rememberBeside(QHash<QString, QSet<QString>> *beside, QStringList *order, QString *prev, const QString &hash)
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

QSet<int> takenTones(const QSet<QString> &near, const QHash<QString, int> &tone)
{
    QSet<int> used;
    for (const QString &hash : near) {
        const auto known = tone.constFind(hash);
        if (known != tone.cend())
            used.insert(*known);
    }
    return used;
}

} // namespace

void fillBlameTones(BlameFile *file)
{
    QHash<QString, QSet<QString>> beside;
    QStringList order;
    QString prev;
    for (int index = 1; index < file->lines.size(); ++index)
        rememberBeside(&beside, &order, &prev, file->lines.at(index).hash);
    QHash<QString, int> tone;
    for (const QString &hash : order)
        tone.insert(hash, spareTone(hash, takenTones(beside.value(hash), tone)));
    for (int index = 1; index < file->lines.size(); ++index)
        file->lines[index].tone = tone.value(file->lines.at(index).hash);
}
