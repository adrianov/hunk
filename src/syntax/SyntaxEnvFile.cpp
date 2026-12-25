// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

int skipSpace(const QString &text, int index)
{
    while (index < text.size() && text.at(index).isSpace())
        ++index;
    return index;
}

bool envKeyChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('.');
}

int envKeyStart(const QString &text, int index)
{
    if (QStringView(text).sliced(index).startsWith(QLatin1String("export ")))
        return skipSpace(text, index + 7);
    return index;
}

int envKeyEnd(const QString &text, int index)
{
    while (index < text.size() && envKeyChar(text.at(index)))
        ++index;
    return index;
}

// A dotenv assignment: optional "export ", then KEY=.
bool envAssign(const QString &text)
{
    const int lead = skipSpace(text, 0);
    if (lead >= text.size() || text.at(lead) == QLatin1Char('#'))
        return false;
    const int start = envKeyStart(text, lead);
    const int end = envKeyEnd(text, start);
    if (end == start)
        return false;
    const int eq = skipSpace(text, end);
    return eq < text.size() && text.at(eq) == QLatin1Char('=');
}

} // namespace

// Unknown paths that are only KEY=value (and # comments) color as .env.
bool envContent(const FileDiff &file, bool left)
{
    int keys = 0;
    for (const DiffRow &row : file.rows) {
        const QString &text = left ? row.leftText : row.rightText;
        const int lead = skipSpace(text, 0);
        if (lead >= text.size())
            continue;
        if (lead == 0 && text.startsWith(QLatin1String("#!")))
            return false;
        if (text.at(lead) == QLatin1Char('#'))
            continue;
        if (!envAssign(text))
            return false;
        ++keys;
    }
    return keys > 0;
}

bool envFile(const QString &base)
{
    const QString name = base.startsWith(QLatin1Char('.')) ? base.mid(1) : base;
    return name == QLatin1String("env") || name.startsWith(QLatin1String("env."));
}
