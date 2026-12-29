// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"

#include <QDateTime>
#include <QHash>
#include <QLocale>

namespace {

QString whenText(qint64 when)
{
    if (when <= 0)
        return {};
    return QLocale::system().toString(QDateTime::fromMSecsSinceEpoch(when), QLocale::ShortFormat);
}

QString lifeBit(const QString &label, const QString &who, qint64 when)
{
    const QString time = whenText(when);
    if (who.isEmpty() && time.isEmpty())
        return {};
    QString text = who.isEmpty() ? label : label + QStringLiteral(" by");
    if (!who.isEmpty())
        text += QLatin1Char(' ') + who;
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
    return joinLife(lifeBit(QStringLiteral("Created"), createdBy, createdAt),
                    lifeBit(QStringLiteral("Modified"), editedBy, editedAt), QStringLiteral("  "));
}

QString FileDiff::lifeTip() const
{
    return joinLife(lifeBit(QStringLiteral("Created"), createdBy, createdAt),
                    lifeBit(QStringLiteral("Modified"), editedBy, editedAt), QStringLiteral("\n"));
}

namespace {

bool hasLife(const FileDiff &file)
{
    return file.createdAt > 0 || file.editedAt > 0 || !file.createdBy.isEmpty() || !file.editedBy.isEmpty();
}

} // namespace

void storeLife(FileDiff *file, const FileLife &life)
{
    if (!file)
        return;
    file->createdBy = life.createdBy;
    file->createdAt = life.createdAt;
    file->editedBy = life.editedBy;
    file->editedAt = life.editedAt;
}

void copyLife(DiffDoc *into, const DiffDoc &from)
{
    if (!into)
        return;
    QHash<QString, FileLife> byPath;
    for (const FileDiff &file : from.files) {
        if (hasLife(file))
            byPath.insert(file.path(), FileLife{file.createdBy, file.createdAt, file.editedBy, file.editedAt});
    }
    for (FileDiff &file : into->files) {
        const auto found = byPath.constFind(file.path());
        if (found != byPath.cend())
            storeLife(&file, *found);
    }
}
