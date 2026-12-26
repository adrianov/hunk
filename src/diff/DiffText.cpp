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

int sideNum(const DiffRow &row, bool old)
{
    return old ? row.leftNum : row.rightNum;
}

bool sideJumps(int last, int num)
{
    return num > 0 && last > 0 && num != last + 1;
}

void noteSide(int *last, int num)
{
    if (num > 0)
        *last = num;
}

int hunkCount(const QList<DiffRow> &rows, int first, int last, bool old)
{
    int count = 0;
    for (int at = first; at <= last; ++at) {
        if (sideNum(rows.at(at), old) > 0)
            ++count;
    }
    return count;
}

int hunkStart(const QList<DiffRow> &rows, int first, int last, bool old)
{
    for (int at = first; at <= last; ++at) {
        const int num = sideNum(rows.at(at), old);
        if (num > 0)
            return num;
    }
    for (int at = first - 1; at >= 0; --at) {
        const int num = sideNum(rows.at(at), old);
        if (num > 0)
            return num;
    }
    return 0;
}

QString hunkLine(const QList<DiffRow> &rows, int first, int last)
{
    return QStringLiteral("@@ -%1,%2 +%3,%4 @@")
        .arg(hunkStart(rows, first, last, true))
        .arg(hunkCount(rows, first, last, true))
        .arg(hunkStart(rows, first, last, false))
        .arg(hunkCount(rows, first, last, false));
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

void appendHunk(QStringList *lines, const QList<DiffRow> &rows, int first, int last)
{
    lines->append(hunkLine(rows, first, last));
    for (int at = first; at <= last; ++at)
        appendRow(lines, rows.at(at));
}

bool hunkBreak(int at, int first, int lastLeft, int lastRight, const DiffRow &row)
{
    return at > first && (sideJumps(lastLeft, row.leftNum) || sideJumps(lastRight, row.rightNum));
}

void appendHunks(QStringList *lines, const QList<DiffRow> &rows)
{
    int first = 0;
    int lastLeft = 0;
    int lastRight = 0;
    for (int at = 0; at < rows.size(); ++at) {
        if (hunkBreak(at, first, lastLeft, lastRight, rows.at(at))) {
            appendHunk(lines, rows, first, at - 1);
            first = at;
            lastLeft = 0;
            lastRight = 0;
        }
        noteSide(&lastLeft, rows.at(at).leftNum);
        noteSide(&lastRight, rows.at(at).rightNum);
    }
    if (!rows.isEmpty())
        appendHunk(lines, rows, first, rows.size() - 1);
}

QString gitLine(const FileDiff &file)
{
    return QStringLiteral("diff --git ") + shownPath(file.oldPath, file.path()) + QLatin1Char(' ')
        + shownPath(file.newPath, file.path());
}

QString fileDiff(const FileDiff &file)
{
    if (file.binary)
        return gitLine(file) + QStringLiteral("\nBinary files differ\n");
    QStringList lines{gitLine(file), QStringLiteral("--- ") + sidePath(file, true),
                      QStringLiteral("+++ ") + sidePath(file, false)};
    appendHunks(&lines, file.rows);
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
