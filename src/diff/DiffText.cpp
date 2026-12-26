// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"

namespace {

QString shownPath(const QString &path, const QString &fallback)
{
    return path.isEmpty() || path == QLatin1String("/dev/null") ? fallback : path;
}

QString sidePath(const FileDiff &file, bool old)
{
    if (old && file.added)
        return QStringLiteral("/dev/null");
    if (!old && file.removed)
        return QStringLiteral("/dev/null");
    return shownPath(old ? file.oldPath : file.newPath, file.path());
}

int sideCount(const FileDiff &file, bool old)
{
    int count = 0;
    for (const DiffRow &row : file.rows) {
        if ((old ? row.leftNum : row.rightNum) > 0)
            ++count;
    }
    return count;
}

int sideStart(const FileDiff &file, bool old)
{
    for (const DiffRow &row : file.rows) {
        const int num = old ? row.leftNum : row.rightNum;
        if (num > 0)
            return num;
    }
    return 0;
}

void appendRow(QStringList *lines, const DiffRow &row)
{
    if (row.kind == RowKind::Del || row.kind == RowKind::Mod)
        lines->append(QLatin1Char('-') + row.leftText);
    if (row.kind == RowKind::Add || row.kind == RowKind::Mod)
        lines->append(QLatin1Char('+') + row.rightText);
    if (row.kind == RowKind::Context)
        lines->append(QLatin1Char(' ') + (row.rightText.isEmpty() ? row.leftText : row.rightText));
}

QString gitLine(const FileDiff &file)
{
    return QStringLiteral("diff --git ") + shownPath(file.oldPath, file.path()) + QLatin1Char(' ')
        + shownPath(file.newPath, file.path());
}

QString hunkLine(const FileDiff &file)
{
    return QStringLiteral("@@ -%1,%2 +%3,%4 @@")
        .arg(sideStart(file, true))
        .arg(sideCount(file, true))
        .arg(sideStart(file, false))
        .arg(sideCount(file, false));
}

QString fileDiff(const FileDiff &file)
{
    if (file.binary)
        return gitLine(file) + QStringLiteral("\nBinary files differ\n");
    QStringList lines{gitLine(file), QStringLiteral("--- ") + sidePath(file, true),
                      QStringLiteral("+++ ") + sidePath(file, false), hunkLine(file)};
    for (const DiffRow &row : file.rows)
        appendRow(&lines, row);
    return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

} // namespace

QString unifiedDiff(const FileDiff &file)
{
    if (!file.binary && file.adds == 0 && file.dels == 0)
        return {};
    return fileDiff(file);
}

QString filesDiff(const DiffDoc &doc, const QList<int> &files)
{
    QString text;
    for (const int file : files) {
        if (file >= 0 && file < doc.files.size())
            text += unifiedDiff(doc.files.at(file));
    }
    return text;
}
