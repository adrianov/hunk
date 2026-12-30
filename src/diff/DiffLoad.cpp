// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>

namespace {

constexpr int kPackedAvg = 110;
constexpr int kPackedLine = 1000;

QStringList plainLines(const QByteArray &bytes)
{
    QStringList lines = QString::fromUtf8(bytes).split(QLatin1Char('\n'));
    if (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();
    return lines;
}

bool packedPath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    return suffix == QLatin1String("js") || suffix == QLatin1String("mjs") || suffix == QLatin1String("cjs")
        || suffix == QLatin1String("css");
}

bool packedMeasure(qint64 chars, int lines, int maxLine)
{
    return lines > 0 && (chars / lines > kPackedAvg || maxLine >= kPackedLine);
}

QString rowText(const DiffRow &row)
{
    return row.rightNum > 0 || !row.rightText.isEmpty() ? row.rightText : row.leftText;
}

bool packedRows(const FileDiff &file)
{
    qint64 chars = 0;
    int lines = 0;
    int maxLine = 0;
    for (const DiffRow &row : file.rows) {
        const int size = rowText(row).size();
        chars += size;
        maxLine = qMax(maxLine, size);
        ++lines;
    }
    return packedMeasure(chars, lines, maxLine);
}

int slashBanner(const QList<DiffRow> &rows)
{
    int count = 0;
    while (count < rows.size() && rowText(rows.at(count)).trimmed().startsWith(QLatin1String("//")))
        ++count;
    return count;
}

int blockBanner(const QList<DiffRow> &rows)
{
    for (int index = 0; index < rows.size(); ++index) {
        if (rowText(rows.at(index)).contains(QLatin1String("*/")))
            return index + 1;
    }
    return 0;
}

int bannerRows(const QList<DiffRow> &rows)
{
    if (rows.isEmpty())
        return 0;
    const QString first = rowText(rows.at(0)).trimmed();
    if (first.startsWith(QLatin1String("//")))
        return slashBanner(rows);
    return first.startsWith(QLatin1String("/*")) ? blockBanner(rows) : 0;
}

bool picturePath(const QString &path)
{
    static const QSet<QString> kinds{QStringLiteral("png"),  QStringLiteral("jpg"),  QStringLiteral("jpeg"),
                                     QStringLiteral("gif"),  QStringLiteral("webp"), QStringLiteral("bmp"),
                                     QStringLiteral("tif"),  QStringLiteral("tiff"), QStringLiteral("avif"),
                                     QStringLiteral("svg")};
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
    if (bytes.contains('\0'))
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
    if (pictureFile(path)) {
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

bool pictureFile(const QString &path)
{
    return picturePath(path);
}

bool loadPending(FileDiff *file, const QString &root)
{
    if (!file || !file->pending)
        return file != nullptr;
    FileDiff loaded;
    if (!loadWorkFile(root, file->path(), &loaded))
        return false;
    loaded.opened = file->opened;
    loaded.createdBy = file->createdBy;
    loaded.createdMail = file->createdMail;
    loaded.createdAt = file->createdAt;
    loaded.editedBy = file->editedBy;
    loaded.editedMail = file->editedMail;
    loaded.editedAt = file->editedAt;
    *file = loaded;
    return true;
}

void packJs(FileDiff *file)
{
    if (!file || file->binary || file->packed || !packedPath(file->path()) || !packedRows(*file))
        return;
    file->rows = file->rows.mid(0, bannerRows(file->rows));
    file->binary = true;
    file->packed = true;
    file->adds = 0;
    file->dels = 0;
}
