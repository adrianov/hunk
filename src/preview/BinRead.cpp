// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BinRead.hpp"

#include "GitText.hpp"
#include "PicRead.hpp"

#include <magic.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QRecursiveMutex>
#include <QMutexLocker>
#include <QProcess>

namespace {

constexpr int kMagicHead = 256 * 1024;

QByteArray diskHead(const QString &root, const QString &path, qint64 *bytes)
{
    const QFileInfo info(QDir(root).filePath(path));
    *bytes = info.exists() ? info.size() : -1;
    QFile file(info.filePath());
    return file.open(QIODevice::ReadOnly) ? file.read(kMagicHead) : QByteArray();
}

QString blobName(const QString &rev, const QString &path)
{
    return (rev == QLatin1String(":") ? QStringLiteral(":") : rev + QLatin1Char(':')) + path;
}

QByteArray procHead(QProcess &process, int max)
{
    QByteArray head;
    while (head.size() < max && process.waitForReadyRead(30000))
        head += process.read(max - head.size());
    head += process.read(max - head.size());
    if (process.state() != QProcess::NotRunning) {
        process.kill();
        process.waitForFinished(3000);
    }
    return head;
}

QByteArray batchLine(QProcess &process)
{
    while (!process.canReadLine() && process.waitForReadyRead(30000)) {
    }
    return process.readLine();
}

bool batchSize(const QByteArray &line, qint64 *bytes)
{
    const QList<QByteArray> parts = line.trimmed().split(' ');
    if (parts.size() < 3 || parts.at(1) != "blob")
        return false;
    bool ok = false;
    *bytes = parts.constLast().toLongLong(&ok);
    return ok;
}

bool startBatch(QProcess *process, const QString &root, const QString &name)
{
    process->setProgram(QStringLiteral("git"));
    process->setArguments({QStringLiteral("-C"), root, QStringLiteral("cat-file"), QStringLiteral("--batch")});
    process->start();
    if (!process->waitForStarted(30000))
        return false;
    process->write(name.toUtf8() + '\n');
    process->closeWriteChannel();
    return true;
}

QByteArray gitHead(const QString &root, const QString &rev, const QString &path, qint64 *bytes)
{
    *bytes = -1;
    QProcess process;
    if (!startBatch(&process, root, blobName(rev, path)) || !batchSize(batchLine(process), bytes) || *bytes < 1)
        return {};
    return procHead(process, int(qMin(qint64(kMagicHead), *bytes)));
}

QByteArray sideHead(const QString &root, const QString &rev, const QString &path, qint64 *bytes)
{
    *bytes = -1;
    if (path.isEmpty())
        return {};
    return rev.isEmpty() ? diskHead(root, path, bytes) : gitHead(root, rev, path, bytes);
}

QString magicDb()
{
    const QDir dir(QCoreApplication::applicationDirPath());
    const QString bundled = dir.filePath(QStringLiteral("../Resources/magic.mgc"));
    return QFileInfo::exists(bundled) ? bundled : dir.filePath(QStringLiteral("magic.mgc"));
}

magic_t magicCookie()
{
    static QRecursiveMutex lock;
    static magic_t cookie = nullptr;
    QMutexLocker<QRecursiveMutex> guard(&lock);
    if (cookie)
        return cookie;
    cookie = magic_open(MAGIC_NONE | MAGIC_ERROR);
    if (!cookie)
        return nullptr;
    if (magic_load(cookie, magicDb().toUtf8().constData()) != 0) {
        magic_close(cookie);
        cookie = nullptr;
    }
    return cookie;
}

QString magicKind(const QByteArray &head)
{
    if (head.isEmpty())
        return {};
    magic_t cookie = magicCookie();
    if (!cookie)
        return {};
    static QRecursiveMutex lock;
    QMutexLocker<QRecursiveMutex> guard(&lock);
    const char *text = magic_buffer(cookie, head.constData(), size_t(head.size()));
    return QString::fromUtf8(text ? text : "");
}

BinSide readSide(const QString &root, const QString &rev, const QString &path)
{
    BinSide side;
    const QByteArray head = sideHead(root, rev, path, &side.bytes);
    side.kind = magicKind(head);
    return side;
}

} // namespace

bool binaryNote(const FileDiff &file)
{
    return file.binary && !imageFile(file);
}

BinSides readBins(const FileDiff &file, const QString &root, const QString &leftRev, const QString &rightRev)
{
    BinSides bins;
    bins.oldOnly = file.removed;
    bins.pair = !file.removed && !file.added && !file.singlePane();
    if (bins.pair || file.removed)
        bins.left = readSide(root, leftRev, revPath(file, true));
    if (!file.removed)
        bins.right = readSide(root, rightRev, revPath(file, false));
    return bins;
}

QString binSize(qint64 bytes)
{
    if (bytes < 0)
        return {};
    return QLocale::system().formattedDataSize(bytes);
}

QString binCaption(const BinSide &side)
{
    const QString size = binSize(side.bytes);
    const QString kind = side.kind.isEmpty() ? QStringLiteral("Binary file") : side.kind;
    return size.isEmpty() ? kind : kind + QStringLiteral("  ") + size;
}

QString binInfo(const BinSides &bins)
{
    const QString left = binSize(bins.left.bytes);
    const QString right = binSize(bins.right.bytes);
    if (left.isEmpty())
        return right;
    if (right.isEmpty() || left == right)
        return left;
    return left + QStringLiteral(" → ") + right;
}
