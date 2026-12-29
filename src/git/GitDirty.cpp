// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

namespace {

QString statusPath(QString path)
{
    const int arrow = path.indexOf(QLatin1String(" -> "));
    return arrow < 0 ? path : path.mid(arrow + 4);
}

QChar dirtyMark(const QString &line, bool staged)
{
    if (staged || line.at(0) != QLatin1Char(' '))
        return line.at(0);
    return line.at(1);
}

} // namespace

QStringList dirtyPaths(const QString &status, const QStringList &fresh, bool staged)
{
    QStringList dirty = staged ? QStringList() : fresh;
    for (const QString &line : status.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        if (line.size() < 4)
            continue;
        const QChar mark = dirtyMark(line, staged);
        if (mark != QLatin1Char(' ') && mark != QLatin1Char('?'))
            dirty.append(statusPath(line.mid(3)));
    }
    return dirty;
}
