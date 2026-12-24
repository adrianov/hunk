// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

int skipLeft(const QString &text, int at)
{
    while (at >= 0 && text.at(at).isSpace())
        --at;
    return at;
}

bool stepBack(const QStringList &lines, int *line, int *at)
{
    if (*at > 0) {
        --*at;
        return true;
    }
    while (*line > 1) {
        --*line;
        *at = lines.at(*line - 1).size() - 1;
        if (*at >= 0)
            return true;
    }
    return false;
}

bool openParen(const QStringList &lines, int line, int closeAt, int *openLine, int *openAt)
{
    int depth = 0;
    int row = line;
    int at = closeAt;
    while (row >= 1 && at >= 0) {
        const QChar ch = lines.at(row - 1).at(at);
        if (ch == QLatin1Char(')'))
            ++depth;
        else if (ch == QLatin1Char('(') && --depth == 0) {
            *openLine = row;
            *openAt = at;
            return true;
        }
        if (!stepBack(lines, &row, &at))
            break;
    }
    return false;
}

QString newType(const QString &text, int end)
{
    if (end < 4 || text.mid(end - 4, 4) != QLatin1String(".new"))
        return {};
    const QString type = constBefore(text, end - 4);
    return type.isEmpty() ? QString() : type + QStringLiteral(".new");
}

bool leftToken(const QStringList &lines, int *line, int *at)
{
    *at = skipLeft(lines.at(*line - 1), *at);
    while (*at < 0 && *line > 1) {
        --*line;
        *at = skipLeft(lines.at(*line - 1), lines.at(*line - 1).size() - 1);
    }
    return *at >= 0;
}

QString newBefore(const QStringList &lines, int line, int openAt)
{
    int at = openAt - 1;
    if (!leftToken(lines, &line, &at))
        return {};
    return newType(lines.at(line - 1), at + 1);
}

bool blankBefore(const QString &text, int end)
{
    for (int at = 0; at < end; ++at) {
        if (!text.at(at).isSpace())
            return false;
    }
    return true;
}

int prevLine(const QStringList &lines, int line)
{
    while (line > 1) {
        --line;
        if (!lines.at(line - 1).trimmed().isEmpty())
            return line;
    }
    return 0;
}

QString parenNew(const QStringList &lines, int line, int closeAt)
{
    int openLine = 0;
    int openAt = 0;
    if (!openParen(lines, line, closeAt, &openLine, &openAt))
        return {};
    return newBefore(lines, openLine, openAt);
}

QString priorNew(const QStringList &lines, int line)
{
    const int prev = prevLine(lines, line);
    if (prev < 1)
        return {};
    const QString text = lines.at(prev - 1);
    int end = text.size();
    while (end > 0 && text.at(end - 1).isSpace())
        --end;
    if (end > 0 && text.at(end - 1) == QLatin1Char(')'))
        return parenNew(lines, prev, end - 1);
    return newType(text, end);
}

} // namespace

QString rubyNewAt(const QStringList &lines, int line, const QString &text, int end)
{
    if (blankBefore(text, end))
        return priorNew(lines, line);
    if (end < 1 || text.at(end - 1) != QLatin1Char(')'))
        return newType(text, end);
    return parenNew(lines, line, end - 1);
}
