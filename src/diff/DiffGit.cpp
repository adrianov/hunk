// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDetail.hpp"

namespace {

int gitBodyAt(const QString &line)
{
    int index = 11;
    while (index < line.size() && line.at(index).isSpace())
        ++index;
    return index;
}

} // namespace

// `diff --git` repeats the same unquoted path, including spaces, when the file is not renamed.
bool sameGitPath(const QString &line, QString *path)
{
    const QString body = line.mid(gitBodyAt(line));
    const int mid = body.size() / 2;
    if (mid < 1 || body.startsWith(QLatin1Char('"')) || body.at(mid) != QLatin1Char(' '))
        return false;
    if (body.left(mid) != body.mid(mid + 1))
        return false;
    *path = body.left(mid);
    return true;
}
