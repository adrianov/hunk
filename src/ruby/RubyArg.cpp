// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

int quoteEnd(const QString &text, int at)
{
    for (int i = at + 1; i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char('\\') && i + 1 < text.size()) {
            ++i;
            continue;
        }
        if (text.at(i) == text.at(at))
            return i;
    }
    return -1;
}

bool readQuote(const QString &text, int at, RubyArg *group)
{
    const int end = quoteEnd(text, at);
    if (end <= at + 1)
        return false;
    group->name = text.mid(at + 1, end - at - 1);
    group->start = at;
    group->end = end + 1;
    return true;
}

bool readSymbol(const QString &text, int at, RubyArg *group)
{
    int next = 0;
    if (!rubyWord(text, at + 1, &group->name, &next))
        return false;
    group->start = at;
    group->end = next;
    return true;
}

bool skipMark(QChar ch)
{
    return ch == QLatin1Char('#') || ch == QLatin1Char(',') || ch == QLatin1Char('\\');
}

int afterParen(const QString &text, int at)
{
    at = rubySkip(text, at);
    if (at < text.size() && text.at(at) == QLatin1Char('('))
        return rubySkip(text, at + 1);
    return at;
}

RubyKind argKind(const QString &text, int at, RubyArg *group)
{
    const QChar ch = text.at(at);
    if (ch == QLatin1Char('\'') || ch == QLatin1Char('"'))
        return readQuote(text, at, group) ? RubyKind::Found : RubyKind::None;
    if (ch == QLatin1Char(':'))
        return readSymbol(text, at, group) ? RubyKind::Found : RubyKind::None;
    return RubyKind::None;
}

} // namespace

bool rubySharedWord(const QString &word)
{
    return word == QLatin1String("shared_context") || word == QLatin1String("shared_examples")
        || word == QLatin1String("shared_examples_for");
}

bool rubyIncludeWord(const QString &word)
{
    return word == QLatin1String("include_context") || word == QLatin1String("include_examples")
        || word == QLatin1String("it_behaves_like") || word == QLatin1String("it_should_behave_like");
}

bool rubyReadFirst(const QStringList &lines, int call, int at, RubyArg *group)
{
    for (int line = call; line <= lines.size() && line < call + kRubyArgLook; ++line) {
        const RubyKind kind = rubyTake(lines.at(line - 1), line == call ? at : 0, group);
        if (kind == RubyKind::Wait)
            continue;
        if (kind != RubyKind::Found)
            return false;
        group->line = line;
        return true;
    }
    return false;
}

bool rubyArgOwns(const RubyArg &group, int line, int at)
{
    return group.line == line || at == line;
}

QString rubySymAt(const QList<RubyArg> &syms, int line, int column, const QString &name)
{
    for (const RubyArg &sym : syms) {
        if (sym.line != line || column < sym.start || column >= sym.end)
            continue;
        if (!name.isEmpty() && sym.name != name)
            continue;
        return sym.name;
    }
    return {};
}

bool rubyHead(const QString &line, QString *word, int *next)
{
    int at = rubySkip(line, 0);
    if (!rubyWord(line, at, word, next))
        return false;
    if (*word != QLatin1String("RSpec"))
        return true;
    at = rubySkip(line, *next);
    if (at >= line.size() || line.at(at) != QLatin1Char('.'))
        return false;
    return rubyWord(line, rubySkip(line, at + 1), word, next);
}

RubyKind rubyTake(const QString &text, int at, RubyArg *group)
{
    at = afterParen(text, at);
    if (at >= text.size() || skipMark(text.at(at)))
        return RubyKind::Wait;
    return argKind(text, at, group);
}

bool rubyOnWord(const QString &line, int column, const QString &word)
{
    const int at = rubySkip(line, 0);
    return column >= at && column < at + word.size() && line.mid(at, word.size()) == word;
}

QStringList rubyFileLines(const QString &root, const QString &path, int line, bool old)
{
    if (line < 1 || root.isEmpty() || path.isEmpty())
        return {};
    const QStringList lines = linesFor(defSpot(root, path, line, 0, {}, {}, false, old));
    return line > lines.size() ? QStringList() : lines;
}
