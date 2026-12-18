// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitText.hpp"

#include "GitDetail.hpp"

#include <QDir>
#include <QFile>

namespace {

int chopEnd(QString *line, bool newline)
{
    if (!newline)
        return 0;
    if (!line->endsWith(QLatin1Char('\r')))
        return 1;
    line->chop(1);
    return 2;
}

void appendLine(SideText *side, QString line, bool newline)
{
    side->ends.append(chopEnd(&line, newline));
    side->lines.append(line);
}

SideText splitSide(const QString &text, bool missing)
{
    SideText side;
    side.missing = missing;
    if (missing || text.isEmpty())
        return side;
    int at = 0;
    while (at < text.size()) {
        const int nl = text.indexOf(QLatin1Char('\n'), at);
        const bool hit = nl >= 0;
        appendLine(&side, hit ? text.mid(at, nl - at) : text.mid(at), hit);
        if (!hit)
            break;
        at = nl + 1;
    }
    return side;
}

QString readDisk(const QString &disk, bool *missing)
{
    QFile file(disk);
    if (!file.open(QIODevice::ReadOnly)) {
        *missing = true;
        return {};
    }
    *missing = false;
    return QString::fromUtf8(file.readAll());
}

QString readBlob(const QString &root, const QString &rev, const QString &path, bool *missing)
{
    const QString spec = rev == QLatin1String(":") ? QStringLiteral(":") + path : rev + QLatin1Char(':') + path;
    const GitCmd cmd = runGit(root, {QStringLiteral("cat-file"), QStringLiteral("-p"), spec});
    *missing = cmd.code != 0;
    return *missing ? QString() : cmd.out;
}

bool sideCovered(const QList<DiffRow> &rows, bool old, int count)
{
    int seen = 0;
    int maxNum = 0;
    for (const DiffRow &row : rows) {
        const int number = old ? row.leftNum : row.rightNum;
        if (number < 1)
            continue;
        ++seen;
        if (number > maxNum)
            maxNum = number;
    }
    return seen == count && maxNum == count;
}

} // namespace

QString revPath(const FileDiff &file, bool old)
{
    const QString path = old ? file.oldPath : file.newPath;
    if (path.isEmpty() || path == QLatin1String("/dev/null"))
        return {};
    return path;
}

QString revertPath(const FileDiff &file)
{
    const QString path = revPath(file, false);
    return path.isEmpty() ? revPath(file, true) : path;
}

SideText loadSide(const QString &root, const QString &rev, const QString &path)
{
    if (path.isEmpty())
        return {QStringList(), {}, true};
    bool missing = false;
    const QString text = rev.isEmpty() ? readDisk(QDir(root).filePath(path), &missing) : readBlob(root, rev, path, &missing);
    return splitSide(text, missing);
}

bool fileCovered(const QList<DiffRow> &rows, int leftCount, int rightCount)
{
    return sideCovered(rows, true, leftCount) && sideCovered(rows, false, rightCount);
}

QByteArray joinLines(const QStringList &lines, const QList<int> &ends)
{
    QByteArray out;
    for (int index = 0; index < lines.size(); ++index) {
        out += lines.at(index).toUtf8();
        int end = index < ends.size() ? ends.at(index) : 1;
        if (end == 0 && index + 1 < lines.size())
            end = 1;
        if (end == 2)
            out += "\r\n";
        else if (end == 1)
            out += '\n';
    }
    return out;
}
