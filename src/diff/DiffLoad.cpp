// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>

namespace {

constexpr int kPackedAvg = 110;

QStringList plainLines(const QByteArray &bytes)
{
    QStringList lines = QString::fromUtf8(bytes).split(QLatin1Char('\n'));
    if (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();
    return lines;
}

bool jsPath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    return suffix == QLatin1String("js") || suffix == QLatin1String("mjs") || suffix == QLatin1String("cjs");
}

bool longAverage(qint64 chars, int lines)
{
    return lines > 0 && chars / lines > kPackedAvg;
}

bool packedRows(const FileDiff &file)
{
    qint64 chars = 0;
    int lines = 0;
    for (const DiffRow &row : file.rows) {
        chars += (row.kind == RowKind::Del ? row.leftText : row.rightText).size();
        ++lines;
    }
    return longAverage(chars, lines);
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

FileDiff bytesFile(const QString &path, const QByteArray &bytes)
{
    if (bytes.contains('\0') || packedJs(path, bytes))
        return binaryFile(path);
    return unchangedFile(path, plainLines(bytes));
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
    *file = bytesFile(path, bytes);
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

bool packedJs(const QString &path, const QByteArray &bytes)
{
    if (!jsPath(path) || bytes.isEmpty())
        return false;
    QList<QByteArray> lines = bytes.split('\n');
    if (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();
    qint64 chars = 0;
    for (const QByteArray &line : lines)
        chars += line.size();
    return longAverage(chars, lines.size());
}

void packJs(FileDiff *file)
{
    if (!file || file->binary || !jsPath(file->path()) || !packedRows(*file))
        return;
    file->binary = true;
    file->rows.clear();
    file->adds = 0;
    file->dels = 0;
}
