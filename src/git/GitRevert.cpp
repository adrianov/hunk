// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include "GitText.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {

bool writeDisk(const QString &root, const QString &path, const QByteArray &bytes, QString *error)
{
    const QString disk = QDir(root).filePath(path);
    QDir().mkpath(QFileInfo(disk).absolutePath());
    QFile file(disk);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(bytes) != bytes.size()) {
        *error = QStringLiteral("Cannot write ") + path;
        return false;
    }
    return true;
}

bool indexClean(const QString &root, const QString &path)
{
    return runGit(root, {QStringLiteral("diff"), QStringLiteral("--quiet"), QStringLiteral("--"), path}).code == 0;
}

QString indexMode(const QString &root, const QString &path)
{
    const QString line = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-s"), QStringLiteral("--"), path}).out;
    const int space = line.indexOf(QLatin1Char(' '));
    return space > 0 ? line.left(space) : QStringLiteral("100644");
}

QString hashBlob(const QString &root, const QByteArray &bytes, QString *error)
{
    const GitCmd hashed = runGit(root, {QStringLiteral("hash-object"), QStringLiteral("-w"), QStringLiteral("--stdin")}, bytes);
    if (hashed.code != 0 || hashed.out.trimmed().isEmpty()) {
        *error = hashed.err.isEmpty() ? QStringLiteral("git hash-object failed") : hashed.err;
        return {};
    }
    return hashed.out.trimmed();
}

bool updateIndex(const QString &root, const QString &path, const QString &hash, QString *error)
{
    const QString info = indexMode(root, path) + QLatin1Char(',') + hash + QLatin1Char(',') + path;
    const GitCmd cmd = runGit(root, {QStringLiteral("update-index"), QStringLiteral("--add"), QStringLiteral("--cacheinfo"), info});
    if (cmd.code == 0)
        return true;
    *error = cmd.err.isEmpty() ? QStringLiteral("git update-index failed") : cmd.err;
    return false;
}

bool writeIndex(const QString &root, const QString &path, const QByteArray &bytes, QString *error)
{
    const bool clean = indexClean(root, path);
    const QString hash = hashBlob(root, bytes, error);
    if (hash.isEmpty() || !updateIndex(root, path, hash, error))
        return false;
    return !clean || writeDisk(root, path, bytes, error);
}

bool removeDisk(const QString &root, const QString &path, QString *error)
{
    const QString disk = QDir(root).filePath(path);
    if (!QFile::exists(disk) || QFile::remove(disk))
        return true;
    *error = QStringLiteral("Cannot delete ") + path;
    return false;
}

bool gitRm(const QString &root, const QString &path, bool cached, QString *error)
{
    QStringList args{QStringLiteral("rm"), QStringLiteral("-f")};
    if (cached)
        args << QStringLiteral("--cached");
    args << QStringLiteral("--ignore-unmatch") << QStringLiteral("--") << path;
    const GitCmd cmd = runGit(root, args);
    if (cmd.code == 0)
        return true;
    *error = cmd.err.isEmpty() ? QStringLiteral("git rm failed") : cmd.err;
    return false;
}

bool dropAdded(const QString &root, const QString &path, bool index, QString *error)
{
    if (!index)
        return removeDisk(root, path, error);
    const bool clean = indexClean(root, path);
    if (!gitRm(root, path, !clean, error))
        return false;
    return !clean || removeDisk(root, path, error);
}

bool storeReverted(const QString &root, const QString &rightRev, const QString &path, const FileDiff &file,
                   const SideText &left, const SideText &right, const QList<RevertPick> &picks, QString *error)
{
    QList<int> ends;
    const QStringList lines = revertLines(left.lines, right.lines, file.rows, picks, left.ends, right.ends, &ends);
    if (lines.isEmpty() && file.added)
        return dropAdded(root, path, rightRev == QLatin1String(":"), error);
    const QByteArray bytes = joinLines(lines, ends);
    if (rightRev == QLatin1String(":"))
        return writeIndex(root, path, bytes, error);
    return writeDisk(root, path, bytes, error);
}

} // namespace

bool revertFile(const QString &root, const QString &leftRev, const QString &rightRev, const FileDiff &file,
                const QList<RevertPick> &picks, QString *error)
{
    const QString path = revertPath(file);
    if (path.isEmpty() || picks.isEmpty())
        return true;
    const SideText left = loadSide(root, leftRev, revPath(file, true));
    const SideText right = loadSide(root, rightRev, revPath(file, false));
    if (!fileCovered(file.rows, left.lines.size(), right.lines.size())) {
        *error = QStringLiteral("Reload the diff and try again");
        return false;
    }
    return storeReverted(root, rightRev, path, file, left, right, picks, error);
}
