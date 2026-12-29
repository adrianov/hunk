// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include "GitDetail.hpp"

#include <QDateTime>

namespace {

QString workHash()
{
    return QStringLiteral("0000000000000000000000000000000000000000");
}

BlameFile oneLine(const BlameLine &line)
{
    BlameFile file;
    file.lines.resize(2);
    file.lines[1] = line;
    file.newest = isWorkHash(line.hash) ? QString() : line.hash;
    return file;
}

BlameFile workBlame()
{
    return oneLine({workHash(), QStringLiteral("Not Committed Yet"), {}, {}, QDateTime::currentSecsSinceEpoch(), {},
                    false, 0});
}

bool pathDirty(const QString &root, const QString &rev, const QString &path)
{
    if (rev.isEmpty())
        return !runGit(root, {QStringLiteral("status"), QStringLiteral("--porcelain"), QStringLiteral("--"), path})
                    .out.trimmed()
                    .isEmpty();
    if (rev == QLatin1String(":"))
        return runGit(root, {QStringLiteral("diff"), QStringLiteral("--cached"), QStringLiteral("--quiet"),
                             QStringLiteral("--"), path})
                   .code
            != 0;
    return false;
}

BlameLine parseCommit(const QString &text)
{
    const QStringList rows = text.split(QLatin1Char('\n'));
    if (rows.size() < 4)
        return {};
    BlameLine line;
    line.hash = rows.at(0).trimmed();
    line.author = rows.at(1);
    line.mail = rows.at(2);
    line.time = rows.at(3).toLongLong();
    line.summary = QStringList(rows.mid(4)).join(QLatin1Char('\n')).trimmed();
    return line.hash.isEmpty() ? BlameLine{} : line;
}

QStringList logArgs(const QString &rev, const QString &path)
{
    QStringList args{QStringLiteral("log"), QStringLiteral("-1"), QStringLiteral("--follow"),
                     QStringLiteral("--format=%H%n%an%n%ae%n%at%n%B")};
    if (!rev.isEmpty() && rev != QLatin1String(":"))
        args << rev;
    args << QStringLiteral("--") << path;
    return args;
}

BlameFile loggedBlame(const QString &root, const QString &rev, const QString &path)
{
    const GitCmd logged = runGit(root, logArgs(rev, path));
    if (logged.code != 0)
        return {};
    const BlameLine line = parseCommit(logged.out);
    return line.hash.isEmpty() ? BlameFile{} : oneLine(line);
}

} // namespace

// Last commit that changed a binary or picture. Empty when that revision has no such file.
BlameFile loadFileBlame(const QString &root, const QString &rev, const QString &path)
{
    if (root.isEmpty() || path.isEmpty() || path == QLatin1String("/dev/null"))
        return {};
    if (pathDirty(root, rev, path))
        return workBlame();
    return loggedBlame(root, rev, path);
}
