// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitLifeWalk.hpp"

#include "GitDetail.hpp"

namespace {

void takeStamp(const QString &row, QString *who, qint64 *when)
{
    const int split = row.indexOf(QChar(0));
    if (split < 0)
        return;
    *who = row.left(split);
    *when = row.mid(split + 1).toLongLong() * 1000;
}

void notePath(QHash<QString, FileLife> *life, const QString &path, const QString &who, qint64 when)
{
    FileLife &slot = (*life)[path];
    if (slot.editedAt <= 0) {
        slot.editedBy = who;
        slot.editedAt = when;
    }
    slot.createdBy = who;
    slot.createdAt = when;
}

void takeRename(QHash<QString, QString> *hist, QHash<QString, FileLife> *life, const QStringList &parts,
                const QString &who, qint64 when)
{
    if (parts.size() < 3)
        return;
    for (auto it = hist->begin(); it != hist->end(); ++it) {
        if (it.value() != parts.at(2))
            continue;
        notePath(life, it.key(), who, when);
        it.value() = parts.at(1);
    }
}

void takeChange(QHash<QString, QString> *hist, QHash<QString, FileLife> *life, const QString &path, const QString &who,
                qint64 when)
{
    for (auto it = hist->cbegin(); it != hist->cend(); ++it) {
        if (it.value() == path)
            notePath(life, it.key(), who, when);
    }
}

void takeCommit(QHash<QString, QString> *hist, QHash<QString, FileLife> *life, const QString &who, qint64 when,
                const QStringList &rows)
{
    for (const QString &row : rows) {
        const QStringList parts = row.split(QLatin1Char('\t'));
        if (parts.isEmpty())
            continue;
        if (parts.at(0).startsWith(QLatin1Char('R')) || parts.at(0).startsWith(QLatin1Char('C')))
            takeRename(hist, life, parts, who, when);
        else if (parts.size() >= 2)
            takeChange(hist, life, parts.at(1), who, when);
    }
}

} // namespace

FileLife parseLife(const QString &log)
{
    FileLife life;
    const QStringList rows = log.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if (rows.isEmpty())
        return life;
    takeStamp(rows.constFirst(), &life.editedBy, &life.editedAt);
    takeStamp(rows.constLast(), &life.createdBy, &life.createdAt);
    return life;
}

void takeLog(QHash<QString, QString> *hist, QHash<QString, FileLife> *life, const QString &log)
{
    for (const QString &commit : log.split(QChar(0x1e), Qt::SkipEmptyParts)) {
        const QStringList rows = commit.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        if (rows.isEmpty())
            continue;
        QString who;
        qint64 when = 0;
        takeStamp(rows.constFirst(), &who, &when);
        takeCommit(hist, life, who, when, rows.mid(1));
    }
}

QHash<QString, FileLife> walkLife(const QString &root, const QString &rev, QHash<QString, QString> hist)
{
    QHash<QString, FileLife> life;
    if (hist.isEmpty() || rev.isEmpty())
        return life;
    const GitCmd logged = runGit(root, {QStringLiteral("log"), QStringLiteral("-M"), QStringLiteral("--name-status"),
                                        QStringLiteral("--format=%x1e%an%x00%at"), rev});
    if (logged.code != 0)
        return life;
    takeLog(&hist, &life, logged.out);
    return life;
}
