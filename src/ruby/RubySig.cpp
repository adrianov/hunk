// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include <QRegularExpression>

namespace {

// The pattern of the line that closes the last heredoc opened on `text`, such as "X = <<~SQL.squish.freeze",
// "[<<~SQL, <<~OTHER]", or "merge(<<~SQL, scope)", or empty. A plain <<SQL closes only at column 0;
// <<~SQL and <<-SQL may close indented.
QString closeTag(const QString &text)
{
    static const QRegularExpression open(QStringLiteral(
        ".*[=(,\\[]\\s*<<([~-]?)(['\"]?)([A-Z_][A-Z0-9_]*)\\2(?:\\.\\w+[!?]?)*(?:[,)\\]].*)?\\s*$"));
    const QRegularExpressionMatch match = open.match(text);
    if (!match.hasMatch())
        return {};
    const QString lead = match.captured(1).isEmpty() ? QString() : QStringLiteral("\\s*");
    return QStringLiteral("^%1%2\\s*$").arg(lead, match.captured(3));
}

// The line that closes a heredoc opened on `line`, or 0.
int heredocEnd(const QStringList &lines, int line)
{
    const QString close = closeTag(lines.at(line - 1));
    return close.isEmpty() ? 0 : lines.indexOf(QRegularExpression(close), line) + 1;
}

int skipQuote(const QString &line, int at)
{
    const QChar quote = line.at(at);
    for (++at; at < line.size(); ++at) {
        if (line.at(at) == QLatin1Char('\\'))
            ++at;
        else if (line.at(at) == quote)
            return at + 1;
    }
    return line.size();
}

bool hashComment(const QString &line, int at)
{
    return line.at(at) == QLatin1Char('#') && (at + 1 >= line.size() || line.at(at + 1) != QLatin1Char('{'));
}

bool nestOpen(QChar ch)
{
    return ch == QLatin1Char('(') || ch == QLatin1Char('[') || ch == QLatin1Char('{');
}

bool nestClose(QChar ch)
{
    return ch == QLatin1Char(')') || ch == QLatin1Char(']') || ch == QLatin1Char('}');
}

int parenDelta(const QString &line)
{
    int depth = 0;
    for (int at = 0; at < line.size(); ++at) {
        const QChar ch = line.at(at);
        if (ch == QLatin1Char('"') || ch == QLatin1Char('\'')) {
            at = skipQuote(line, at) - 1;
            continue;
        }
        if (hashComment(line, at))
            break;
        if (nestOpen(ch))
            ++depth;
        else if (nestClose(ch))
            --depth;
    }
    return depth;
}

bool sigDone(const QString &line, int depth)
{
    const QString trimmed = line.trimmed();
    return depth <= 0 && !trimmed.endsWith(QLatin1Char(',')) && !trimmed.endsWith(QLatin1Char('\\'));
}

bool headWord(const QString &line, QLatin1String word)
{
    const int at = rubySkip(line, 0);
    if (!line.mid(at).startsWith(word))
        return false;
    const int end = at + word.size();
    return end >= line.size() || (!line.at(end).isLetterOrNumber() && line.at(end) != QLatin1Char('_'));
}

bool unitLine(const QString &line)
{
    return headWord(line, QLatin1String("def")) || headWord(line, QLatin1String("class"))
        || headWord(line, QLatin1String("module")) || headWord(line, QLatin1String("end"));
}

int nestEnd(const QStringList &lines, int line)
{
    int depth = 0;
    for (int at = line; at <= lines.size(); ++at) {
        const QString text = lines.at(at - 1);
        if (at > line && depth > 0 && unitLine(text))
            return at - 1;
        depth += parenDelta(text);
        if (sigDone(text, depth) || (depth <= 0 && at >= line + 6))
            return at;
    }
    return lines.size();
}

} // namespace

int rubySigEnd(const QStringList &lines, int line)
{
    return qMax(heredocEnd(lines, line), nestEnd(lines, line));
}

int rubyUseEnd(const QStringList &lines, int line)
{
    if (line < 1 || line > lines.size() || parenDelta(lines.at(line - 1)) <= 0)
        return line;
    return rubySigEnd(lines, line);
}

QString rubyJoin(const QStringList &lines, int first, int last)
{
    return lines.mid(first - 1, last - first + 1).join(QLatin1Char('\n'));
}
