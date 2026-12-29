// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include <QHash>
#include <QSet>

namespace {

constexpr int kWorkTone = kBlameTones - 1;

int spareTone(int next, const QSet<int> &used)
{
    for (int step = 0; step < kWorkTone; ++step) {
        const int tone = (next + step) % kWorkTone;
        if (!used.contains(tone))
            return tone;
    }
    return next;
}

void collectNeighbors(const BlameFile &file, QHash<QString, QSet<QString>> &beside, QStringList &order)
{
    QString prev;
    for (const BlameLine &line : file.lines) {
        const QString &hash = line.hash;
        if (hash.isEmpty() || hash == prev)
            continue;
        if (!beside.contains(hash)) {
            beside.insert(hash, {});
            order.append(hash);
        }
        if (!prev.isEmpty()) {
            beside[hash].insert(prev);
            beside[prev].insert(hash);
        }
        prev = hash;
    }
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

void labelFile(BlameFile &file, const QHash<QString, int> &tones)
{
    for (BlameLine &line : file.lines) {
        line.newest = !line.hash.isEmpty() && line.hash == file.newest;
        line.label = blameLabel(line, line.newest);
        line.tone = tones.value(line.hash);
    }
}

} // namespace

void fillBlameLabels(BlameSides &sides)
{
    QHash<QString, QSet<QString>> beside;
    QStringList order;
    collectNeighbors(sides.left, beside, order);
    collectNeighbors(sides.right, beside, order);

    // Walk the whole palette before reusing colors, skipping neighbors on either side.
    QHash<QString, int> tones;
    int next = 0;
    for (const QString &hash : order) {
        if (hash.startsWith(u"0000000")) {
            tones.insert(hash, kWorkTone);
            continue;
        }
        const int tone = spareTone(next, takenTones(beside.value(hash), tones));
        tones.insert(hash, tone);
        next = (tone + 1) % kWorkTone;
    }
    labelFile(sides.left, tones);
    labelFile(sides.right, tones);
}
