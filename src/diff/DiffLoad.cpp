// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>

namespace {

QStringList plainLines(const QByteArray &bytes)
{
    QStringList lines = QString::fromUtf8(bytes).split(QLatin1Char('\n'));
    if (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();
    return lines;
}

bool picturePath(const QString &path)
{
    static const QSet<QString> kinds{QStringLiteral("png"),  QStringLiteral("jpg"), QStringLiteral("jpeg"),
                                     QStringLiteral("gif"),  QStringLiteral("webp"), QStringLiteral("bmp"),
                                     QStringLiteral("tif"),  QStringLiteral("tiff")};
    return kinds.contains(QFileInfo(path).suffix().toLower());
}

bool readDisk(const QString &disk, QByteArray *bytes)
{
    QFile input(disk);
    if (!input.open(QIODevice::ReadOnly))
        return false;
    *bytes = input.readAll();
    return true;
}

FileDiff binaryFile(const QString &path)
{
    FileDiff file;
    file.oldPath = path;
    file.newPath = path;
    file.binary = true;
    file.plain = true;
    return file;
}

} // namespace

bool loadWorkFile(const QString &root, const QString &path, FileDiff *file)
{
    if (!file)
        return false;
    const QString disk = QDir(root).filePath(path);
    if (!QFileInfo(disk).isFile())
        return false;
    if (picturePath(path)) {
        *file = binaryFile(path);
        seedModified(file, root);
        return true;
    }
    QByteArray bytes;
    if (!readDisk(disk, &bytes))
        return false;
    const bool binary = bytes.contains('\0');
    *file = binary ? binaryFile(path) : unchangedFile(path, plainLines(bytes));
    seedModified(file, root);
    return true;
}

bool loadPlain(const QString &root, const QString &path, FileDiff *file)
{
    if (!loadWorkFile(root, path, file))
        return false;
    file->opened = true;
    return true;
}
