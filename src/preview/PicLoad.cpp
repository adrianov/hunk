// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicRead.hpp"

#include "GitText.hpp"
#include "PicCode.hpp"
#include "PicJpeg.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QProcess>
#include <QSet>

namespace {

QString imageKind(const QString &path)
{
    QString ext = QFileInfo(path).suffix().toLower();
    if (ext == QLatin1String("jpg"))
        return QStringLiteral("jpeg");
    if (ext == QLatin1String("tif"))
        return QStringLiteral("tiff");
    return ext;
}

bool knownImage(const QString &ext)
{
    if (ext.isEmpty())
        return false;
    static const QSet<QString> drawn{QStringLiteral("png"),  QStringLiteral("jpg"),  QStringLiteral("jpeg"),
                                     QStringLiteral("gif"),  QStringLiteral("webp"), QStringLiteral("bmp"),
                                     QStringLiteral("tif"),  QStringLiteral("tiff"), QStringLiteral("svg"),
                                     QStringLiteral("avif")};
    if (drawn.contains(ext))
        return true;
    const QList<QByteArray> formats = QImageReader::supportedImageFormats();
    for (const QByteArray &fmt : formats)
        if (ext == QString::fromLatin1(fmt).toLower())
            return true;
    return false;
}

bool webpBytes(const QByteArray &bytes)
{
    return bytes.size() >= 12 && bytes.startsWith("RIFF") && bytes.mid(8, 4) == "WEBP";
}

bool avifBytes(const QByteArray &bytes)
{
    if (bytes.size() < 12 || bytes.mid(4, 4) != "ftyp")
        return false;
    const QByteArray brand = bytes.mid(8, 4);
    return brand == "avif" || brand == "avis";
}

bool svgBytes(const QByteArray &bytes)
{
    const QByteArray head = bytes.left(2048).trimmed();
    return head.contains("<svg") || head.contains("<SVG");
}

QByteArray diskBytes(const QString &root, const QString &path)
{
    QFile file(QDir(root).filePath(path));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QString blobName(const QString &rev, const QString &path)
{
    if (rev == QLatin1String(":"))
        return QStringLiteral(":") + path;
    return rev + QLatin1Char(':') + path;
}

bool ran(QProcess *process)
{
    process->start();
    return process->waitForFinished(30000) && process->exitCode() == 0;
}

QByteArray gitBytes(const QString &root, const QString &rev, const QString &path)
{
    QProcess process;
    process.setProgram(QStringLiteral("git"));
    process.setArguments({QStringLiteral("-C"), root, QStringLiteral("cat-file"), QStringLiteral("-p"),
                          blobName(rev, path)});
    if (!ran(&process))
        return {};
    return process.readAllStandardOutput();
}

QByteArray sideBytes(const QString &root, const QString &rev, const QString &path)
{
    if (path.isEmpty())
        return {};
    return rev.isEmpty() ? diskBytes(root, path) : gitBytes(root, rev, path);
}

QImage loadImage(const QByteArray &bytes)
{
    if (bytes.isEmpty() || !jpegReady(bytes))
        return {};
    if (webpBytes(bytes))
        return readWebp(bytes);
    if (avifBytes(bytes))
        return readAvif(bytes);
    if (svgBytes(bytes))
        return readSvg(bytes);
    QImage image;
    image.loadFromData(bytes);
    return image;
}

qint64 byteCount(const QByteArray &bytes, const QImage &image)
{
    if (!bytes.isEmpty() || !image.isNull())
        return bytes.size();
    return -1;
}

void takeSide(QImage *image, qint64 *bytes, const QByteArray &data)
{
    *image = loadImage(data);
    *bytes = byteCount(data, *image);
}

} // namespace

bool imageFile(const FileDiff &file)
{
    return knownImage(imageKind(file.path())) || knownImage(imageKind(file.oldPath));
}

PicRaw readPics(const FileDiff &file, const QString &root, const QString &leftRev, const QString &rightRev)
{
    PicRaw raw;
    raw.oldOnly = file.removed;
    raw.pair = !file.removed && !file.added && !file.singlePane();
    if (raw.pair || file.removed)
        takeSide(&raw.left, &raw.leftBytes, sideBytes(root, leftRev, revPath(file, true)));
    if (!file.removed)
        takeSide(&raw.right, &raw.rightBytes, sideBytes(root, rightRev, revPath(file, false)));
    return raw;
}

namespace {

QPixmap asPix(const QImage &image, qreal ratio)
{
    if (image.isNull())
        return {};
    QPixmap pix = QPixmap::fromImage(image);
    pix.setDevicePixelRatio(ratio > 0 ? ratio : 1);
    return pix;
}

} // namespace

PicSides showPics(const PicRaw &raw, qreal ratio)
{
    PicSides pics;
    pics.pair = raw.pair;
    pics.oldOnly = raw.oldOnly;
    pics.leftPx = raw.left.size();
    pics.rightPx = raw.right.size();
    pics.leftBytes = raw.leftBytes;
    pics.rightBytes = raw.rightBytes;
    pics.left = asPix(raw.left, ratio);
    pics.right = asPix(raw.right, ratio);
    return pics;
}
