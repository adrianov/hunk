// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include "GitDetail.hpp"

#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QSet>

namespace {

QStringList blameArgs(const QString &rev, const QString &path)
{
    // -w skips spacing-only edits. -M and -C keep moved lines on the earlier commit.
    QStringList args = QStringLiteral("blame --porcelain -w -M -C").split(QLatin1Char(' '));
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

QByteArray commitList(const BlameFile &file)
{
    QByteArray list;
    QSet<QString> seen;
    for (int index = 1; index < file.lines.size(); ++index) {
        const QString &hash = file.lines.at(index).hash;
        if (hash.isEmpty() || isWorkHash(hash) || seen.contains(hash))
            continue;
        seen.insert(hash);
        list += hash.toUtf8() + '\n';
    }
    return list;
}

void takeMessages(const QString &text, QHash<QString, QString> *messages)
{
    const QStringList parts = text.split(QChar(0));
    for (int index = 0; index + 1 < parts.size(); index += 2) {
        const QString hash = parts.at(index).trimmed();
        const QString body = parts.at(index + 1).trimmed();
        if (!hash.isEmpty() && !body.isEmpty())
            messages->insert(hash, body);
    }
}

QHash<QString, QString> commitMessages(const QString &root, const QByteArray &list)
{
    QHash<QString, QString> messages;
    if (list.isEmpty())
        return messages;
    const GitCmd logged = runGit(root,
                                 {QStringLiteral("log"), QStringLiteral("--no-walk"), QStringLiteral("--stdin"),
                                  QStringLiteral("--pretty=format:%H%x00%B%x00")},
                                 list);
    if (logged.code == 0)
        takeMessages(logged.out, &messages);
    return messages;
}

void fillBlameMessages(const QString &root, BlameFile *file)
{
    const QHash<QString, QString> messages = commitMessages(root, commitList(*file));
    for (int index = 1; index < file->lines.size(); ++index) {
        const QString message = messages.value(file->lines.at(index).hash);
        if (!message.isEmpty())
            file->lines[index].summary = message;
    }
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
    if (blamed.code == 0) {
        BlameFile file = parseBlame(blamed.out);
        fillBlameMessages(root, &file);
        return file;
    }
    if (rev.isEmpty())
        return diskBlame(root, path);
    return {};
}

BlameSides loadBlameSides(const QString &root, const QString &leftRev, const QString &rightRev, const QString &oldPath,
                          const QString &newPath, bool binary)
{
    if (binary)
        return {loadFileBlame(root, leftRev, oldPath), loadFileBlame(root, rightRev, newPath)};
    return {loadBlame(root, leftRev, oldPath), loadBlame(root, rightRev, newPath)};
}
