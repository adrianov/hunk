// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

QString shebangWord(const QString &line, int *index)
{
    int i = *index;
    while (i < line.size() && line.at(i).isSpace())
        ++i;
    const int start = i;
    while (i < line.size() && !line.at(i).isSpace())
        ++i;
    *index = i;
    return line.mid(start, i - start);
}

QString shebangBase(const QString &path)
{
    const int slash = path.lastIndexOf(QLatin1Char('/'));
    return slash < 0 ? path : path.mid(slash + 1);
}

bool shellName(const QString &name)
{
    return name == QLatin1String("sh") || name == QLatin1String("bash") || name == QLatin1String("zsh")
        || name == QLatin1String("dash") || name == QLatin1String("ksh");
}

bool shellShebang(const QString &line)
{
    if (!line.startsWith(QLatin1String("#!")))
        return false;
    int index = 2;
    QString word = shebangWord(line, &index);
    if (shebangBase(word) == QLatin1String("env")) {
        word = shebangWord(line, &index);
        while (word.startsWith(QLatin1Char('-')))
            word = shebangWord(line, &index);
    }
    return shellName(shebangBase(word));
}

} // namespace

// Unknown paths whose first line is a shell shebang color as shell.
bool shellContent(const FileDiff &file, bool left)
{
    for (const DiffRow &row : file.rows) {
        const QString text = (left ? row.leftText : row.rightText).trimmed();
        if (text.isEmpty())
            continue;
        return shellShebang(text);
    }
    return false;
}
