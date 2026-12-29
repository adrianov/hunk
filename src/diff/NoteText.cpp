// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDetail.hpp"

#include <QStringList>

namespace {

int skipSpace(const QString &line)
{
    int at = 0;
    while (at < line.size() && line.at(at).isSpace())
        ++at;
    return at;
}

int markLen(const QString &rest)
{
    if (rest.startsWith(QLatin1String("///")) || rest.startsWith(QLatin1String("//!")))
        return 3;
    if (rest.startsWith(QLatin1String("//")))
        return 2;
    if (rest.startsWith(QLatin1Char('#')) && (rest.size() == 1 || rest.at(1) != QLatin1Char('{')))
        return 1;
    return 0;
}

// Drop a line comment mark and one following space. Nested indent stays, so a
// Markdown list or fence still lines up after the mark is gone.
QString dropMark(const QString &raw)
{
    QString rest = raw.mid(skipSpace(raw));
    rest.remove(0, markLen(rest));
    if (rest.startsWith(QLatin1Char(' ')))
        rest.remove(0, 1);
    while (!rest.isEmpty() && rest.back().isSpace())
        rest.chop(1);
    return rest;
}

} // namespace

QString noteText(const QString &comment)
{
    QStringList lines;
    bool gap = false;
    for (const QString &raw : comment.split(QLatin1Char('\n'))) {
        const QString line = dropMark(raw);
        if (line.isEmpty()) {
            gap = !lines.isEmpty();
            continue;
        }
        if (gap) {
            lines.append(QString());
            gap = false;
        }
        lines.append(line);
    }
    return lines.join(QLatin1Char('\n'));
}
