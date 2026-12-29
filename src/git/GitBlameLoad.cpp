// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include "GitDetail.hpp"

#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QFile>

namespace {

QStringList blameArgs(const QString &rev, const QString &path)
{
    // -w skips a spacing-only edit, the same default IntelliJ and RubyMine use for annotate.
    QStringList args{QStringLiteral("blame"), QStringLiteral("--porcelain"), QStringLiteral("-w")};
    if (rev == QLatin1String(":"))
        args << QStringLiteral("--contents") << QStringLiteral("-") << QStringLiteral("HEAD");
    else if (!rev.isEmpty())
        args << rev;
    args << QStringLiteral("--") << path;
    return args;
}

BlameFile freshBlame(const QByteArray &raw)
{
    if (raw.isEmpty() || raw.contains('\0'))
        return {};
    QString text = QString::fromUtf8(raw);
    if (text.endsWith(QLatin1Char('\n')))
        text.chop(1);
    BlameFile file;
    file.lines.resize(text.count(QLatin1Char('\n')) + 2);
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const QString hash = QStringLiteral("0000000000000000000000000000000000000000");
    for (int index = 1; index < file.lines.size(); ++index)
        file.lines[index] = BlameLine{hash, QStringLiteral("Not Committed Yet"), {}, {}, now, {}, false, 0};
    return file;
}

BlameFile diskBlame(const QString &root, const QString &path)
{
    QFile file(QDir(root).filePath(path));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return freshBlame(file.readAll());
}

bool takeIndex(const QString &root, const QString &rev, const QString &path, QByteArray *input)
{
    if (rev != QLatin1String(":"))
        return true;
    const GitCmd shown = runGit(root, {QStringLiteral("show"), QLatin1Char(':') + path});
    if (shown.code != 0)
        return false;
    *input = shown.out.toUtf8();
    return true;
}

} // namespace

BlameFile loadBlame(const QString &root, const QString &rev, const QString &path)
{
    if (root.isEmpty() || path.isEmpty() || path == QLatin1String("/dev/null"))
        return {};
    QByteArray input;
    if (!takeIndex(root, rev, path, &input))
        return {};
    const GitCmd blamed = runGit(root, blameArgs(rev, path), input);
    if (blamed.code == 0)
        return parseBlame(blamed.out);
    if (rev.isEmpty())
        return diskBlame(root, path);
    return {};
}

BlameSides loadBlameSides(const QString &root, const QString &leftRev, const QString &rightRev, const QString &oldPath,
                          const QString &newPath)
{
    return {loadBlame(root, leftRev, oldPath), loadBlame(root, rightRev, newPath)};
}
