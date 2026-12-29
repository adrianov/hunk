// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include <QDateTime>
#include <QHash>

namespace {

struct BlameMeta {
    QString author;
    QString mail;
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

bool takeMail(const QString &row, const QString &hash, QHash<QString, BlameMeta> *meta)
{
    if (!row.startsWith(QLatin1String("author-mail ")))
        return false;
    QString mail = row.mid(12);
    if (mail.startsWith(QLatin1Char('<')) && mail.endsWith(QLatin1Char('>')))
        mail = mail.mid(1, mail.size() - 2);
    if (mail != QLatin1String("not.committed.yet") && mail != QLatin1String("external.file"))
        (*meta)[hash].mail = mail;
    return true;
}

bool takeMeta(const QString &row, const QString &hash, QHash<QString, BlameMeta> *meta)
{
    if (row.startsWith(QLatin1String("author "))) {
        QString author = row.mid(7);
        if (author == QLatin1String("External file (--contents)"))
            author = QStringLiteral("Not Committed Yet");
        (*meta)[hash].author = author;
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
    file->lines[finalLine] = BlameLine{hash, info.author, info.mail, info.summary, info.time, {}, false, 0, {}};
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
        if (takeMail(row, hash, &meta) || takeMeta(row, hash, &meta))
            continue;
        if (headerLine(row, &hash, &finalLine) && !meta.contains(hash))
            meta.insert(hash, {});
    }
    finishNewest(&file);
    return file;
}

namespace {

QString blameWhen(qint64 time)
{
    const QDate day = QDateTime::fromSecsSinceEpoch(time).date();
    const QDate today = QDate::currentDate();
    if (day == today)
        return QStringLiteral("Today");
    if (day == today.addDays(-1))
        return QStringLiteral("Yesterday");
    return day.toString(QStringLiteral("dd.MM.yy"));
}

} // namespace

QString blameLabel(const BlameLine &line, bool newest)
{
    if (line.hash.isEmpty())
        return {};
    QString label = blameWhen(line.time) + QLatin1Char(' ') + line.author;
    if (newest)
        label += QStringLiteral(" *");
    return label;
}

QString blameHead(const BlameLine &line)
{
    if (line.hash.isEmpty())
        return {};
    QString head = QDateTime::fromSecsSinceEpoch(line.time).toString(QStringLiteral("dd.MM.yy HH:mm"))
        + QLatin1Char(' ') + line.author;
    return line.newest ? head + QStringLiteral(" *") : head;
}

void fillBlameLabels(BlameFile *file)
{
    if (!file)
        return;
    for (int index = 1; index < file->lines.size(); ++index) {
        BlameLine &line = file->lines[index];
        if (line.hash.isEmpty()) {
            line.label.clear();
            line.head.clear();
            line.newest = false;
            continue;
        }
        line.newest = line.hash == file->newest;
        line.label = blameLabel(line, line.newest);
        line.head = blameHead(line);
    }
    fillBlameTones(file);
}
