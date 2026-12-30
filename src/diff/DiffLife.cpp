// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"

#include <QDateTime>
#include <QHash>
#include <QLocale>

QString lifeDay(qint64 when)
{
    if (when <= 0)
        return {};
    const QDate day = QDateTime::fromMSecsSinceEpoch(when).date();
    const QDate today = QDate::currentDate();
    if (day == today)
        return QStringLiteral("Today");
    if (day == today.addDays(-1))
        return QStringLiteral("Yesterday");
    return QLocale::system().toString(day, QLocale::ShortFormat);
}

QString lifeClock(qint64 when)
{
    if (when <= 0)
        return {};
    return QLocale::system().toString(QDateTime::fromMSecsSinceEpoch(when).time(), QLocale::ShortFormat);
}

QString lifeWhen(qint64 when)
{
    const QString day = lifeDay(when);
    if (day.isEmpty())
        return {};
    return day + QLatin1Char(' ') + lifeClock(when);
}

namespace {

QString lifeWho(const QString &who, const QString &mail)
{
    if (who.isEmpty())
        return mail;
    if (mail.isEmpty())
        return who;
    return who + QStringLiteral(" <") + mail + QLatin1Char('>');
}

QString lifeBit(const QString &label, const QString &who, const QString &mail, qint64 when)
{
    const QString person = lifeWho(who, mail);
    const QString time = lifeWhen(when);
    if (person.isEmpty() && time.isEmpty())
        return {};
    QString text = person.isEmpty() ? label : label + QStringLiteral(" by");
    if (!person.isEmpty())
        text += QLatin1Char(' ') + person;
    if (!time.isEmpty())
        text += QLatin1Char(' ') + time;
    return text;
}

QString joinLife(const QString &created, const QString &edited, const QString &sep)
{
    if (created.isEmpty())
        return edited;
    if (edited.isEmpty())
        return created;
    return created + sep + edited;
}

} // namespace

QString FileDiff::lifeText() const
{
    return joinLife(lifeBit(QStringLiteral("Created"), createdBy, createdMail, createdAt),
                    lifeBit(QStringLiteral("Modified"), editedBy, editedMail, editedAt), QStringLiteral("\n"));
}

QString FileDiff::lifeTip() const
{
    return lifeText();
}

namespace {

bool hasLife(const FileDiff &file)
{
    return file.createdAt > 0 || file.editedAt > 0 || !file.createdBy.isEmpty() || !file.editedBy.isEmpty()
        || !file.createdMail.isEmpty() || !file.editedMail.isEmpty();
}

} // namespace

void storeLife(FileDiff *file, const FileLife &life)
{
    if (!file)
        return;
    file->createdBy = life.createdBy;
    file->createdMail = life.createdMail;
    file->createdAt = life.createdAt;
    file->editedBy = life.editedBy;
    file->editedMail = life.editedMail;
    file->editedAt = life.editedAt;
}

void copyLife(DiffDoc *into, const DiffDoc &from)
{
    if (!into)
        return;
    QHash<QString, FileLife> byPath;
    for (const FileDiff &file : from.files) {
        if (hasLife(file))
            byPath.insert(file.path(), FileLife{file.createdBy, file.createdMail, file.createdAt, file.editedBy,
                                                file.editedMail, file.editedAt});
    }
    for (FileDiff &file : into->files) {
        const auto found = byPath.constFind(file.path());
        if (found != byPath.cend())
            storeLife(&file, *found);
    }
}
