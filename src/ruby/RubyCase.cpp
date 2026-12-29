// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool headWord(const QString &line, QLatin1String word)
{
    const int at = rubySkip(line, 0);
    if (!line.mid(at).startsWith(word))
        return false;
    const int end = at + word.size();
    return end >= line.size() || !rubyWordChar(line.at(end));
}

bool caseWord(const QString &line, int at)
{
    if (at < 0 || !line.mid(at).startsWith(QLatin1String("case")))
        return false;
    if (at > 0 && rubyWordChar(line.at(at - 1)))
        return false;
    const int end = at + 4;
    return end >= line.size() || !rubyWordChar(line.at(end));
}

bool plainEq(const QString &line, int at)
{
    if (line.at(at) != QLatin1Char('='))
        return false;
    if (at > 0 && QStringLiteral("=<>!").contains(line.at(at - 1)))
        return false;
    return at + 1 >= line.size() || !QStringLiteral("=>~").contains(line.at(at + 1));
}

// `case` at the start of the line, or the right-hand side of `name = case`.
bool opensCase(const QString &line)
{
    if (caseWord(line, rubySkip(line, 0)))
        return true;
    for (int at = 0; at < line.size(); ++at) {
        if (plainEq(line, at) && caseWord(line, rubySkip(line, at + 1)))
            return true;
    }
    return false;
}

bool blockStop(const QString &line)
{
    return headWord(line, QLatin1String("def")) || headWord(line, QLatin1String("class"))
        || headWord(line, QLatin1String("module"));
}

bool skipRow(const QString &row, int limit)
{
    return row.trimmed().isEmpty() || rubyIndent(row) > limit;
}

bool leftCase(const QString &row, int indent, int whenIndent)
{
    return blockStop(row) || (rubyEndLine(row) && indent < whenIndent);
}

int caseAbove(const QStringList &lines, int line, int whenIndent)
{
    int limit = whenIndent;
    for (int at = line - 1; at >= 1; --at) {
        const QString row = lines.at(at - 1);
        if (skipRow(row, limit))
            continue;
        const int indent = rubyIndent(row);
        if (opensCase(row) && indent <= whenIndent)
            return at;
        limit = qMin(limit, indent);
        if (leftCase(row, indent, whenIndent))
            return 0;
    }
    return 0;
}

int caseHead(const QStringList &lines, int line)
{
    const QString text = lines.at(line - 1);
    if (opensCase(text))
        return line;
    if (!headWord(text, QLatin1String("when")))
        return 0;
    return caseAbove(lines, line, rubyIndent(text));
}

bool lineHasEnd(const QString &line)
{
    for (int at = 0; at < line.size(); ++at) {
        if (rubyWordHit(line, at, QStringLiteral("end")))
            return true;
    }
    return false;
}

int caseLast(const QStringList &lines, int head)
{
    // `name = case` looks like an endless method, so only a real `end` closes the line.
    if (lineHasEnd(lines.at(head - 1)))
        return head;
    const int indent = rubyIndent(lines.at(head - 1));
    for (int at = head + 1; at <= lines.size(); ++at) {
        if (rubyIndent(lines.at(at - 1)) <= indent && rubyEndLine(lines.at(at - 1)))
            return at;
    }
    return lines.size();
}

} // namespace

// Whole case around a `case` or `when` line, or empty when that line is neither.
QString rubyCaseText(const QStringList &lines, int line)
{
    if (line < 1 || line > lines.size())
        return {};
    const int head = caseHead(lines, line);
    return head > 0 ? rubyJoin(lines, head, caseLast(lines, head)) : QString();
}
