// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffHead.hpp"

namespace {

QString rowText(const DiffRow &row)
{
    return row.rightNum > 0 ? row.rightText : row.leftText;
}

bool listed(const QString &text, const char *const *words)
{
    for (; *words; ++words) {
        if (text == QLatin1String(*words))
            return true;
    }
    return false;
}

bool prefixed(const QString &text, const char *const *prefs)
{
    for (; *prefs; ++prefs) {
        if (text.startsWith(QLatin1String(*prefs)))
            return true;
    }
    return false;
}

bool preprocLine(const QString &text)
{
    static const char *const kDirs[] = {"include", "define", "undef", "ifdef", "ifndef", "endif",
                                        "pragma",  "error",  "warning", "line", nullptr};
    if (!text.startsWith(QLatin1Char('#')))
        return false;
    const QString rest = text.mid(1).trimmed();
    const QString word = rest.section(QLatin1Char(' '), 0, 0);
    return listed(word, kDirs) || word == QLatin1String("if") || word == QLatin1String("else")
        || word == QLatin1String("elif");
}

bool rubyDo(const QString &text)
{
    const int at = text.lastIndexOf(QLatin1String(" do"));
    if (at < 0)
        return false;
    const QString rest = text.mid(at + 3).trimmed();
    return rest.isEmpty() || (rest.startsWith(QLatin1Char('|')) && rest.endsWith(QLatin1Char('|')));
}

int nextCode(const QList<DiffRow> &rows, int at)
{
    while (at < rows.size() && (blankLine(rows, at) || commentLine(rows, at)))
        ++at;
    return at < rows.size() ? at : -1;
}

bool openText(const QString &text)
{
    return text.endsWith(QLatin1Char('{')) || text.endsWith(QLatin1Char(':')) || rubyDo(text);
}

bool openNext(const QList<DiffRow> &rows, int at)
{
    const int next = nextCode(rows, at + 1);
    if (next < 0)
        return false;
    return trimText(rows, next) == QLatin1String("{") || lineIndent(rows, next) > lineIndent(rows, at);
}

QString firstWord(const QString &text)
{
    int at = 0;
    while (at < text.size() && (text.at(at).isLetter() || text.at(at) == QLatin1Char('_')))
        ++at;
    return text.left(at);
}

} // namespace

QString trimText(const QList<DiffRow> &rows, int at)
{
    return rowText(rows.at(at)).trimmed();
}

bool blankLine(const QList<DiffRow> &rows, int at)
{
    return trimText(rows, at).isEmpty();
}

int lineIndent(const QList<DiffRow> &rows, int at)
{
    const QString text = rowText(rows.at(at));
    int indent = 0;
    while (indent < text.size() && text.at(indent) == QLatin1Char(' '))
        ++indent;
    return indent;
}

bool commentLine(const QList<DiffRow> &rows, int at)
{
    static const char *const kPref[] = {"//", "/*", "*/", "--", "<!--", nullptr};
    const QString text = trimText(rows, at);
    if (prefixed(text, kPref) || text == QLatin1String("*") || text.startsWith(QLatin1String("* ")))
        return true;
    return text.startsWith(QLatin1Char('#')) && !preprocLine(text);
}

bool closerLine(const QList<DiffRow> &rows, int at)
{
    static const char *const kClose[] = {"end",        "}",     "fi",        "done",      "esac",
                                         "endif",      "endfunction", "endmacro", "endforeach",
                                         "endwhile",   "endblock", nullptr};
    const QString text = trimText(rows, at);
    if (listed(text, kClose) || text.startsWith(QLatin1Char('}')))
        return true;
    return text.startsWith(QLatin1String("end ")) || text.startsWith(QLatin1String("end."))
        || text.startsWith(QLatin1String("end;"));
}

bool opensBlock(const QList<DiffRow> &rows, int at)
{
    if (blankLine(rows, at) || commentLine(rows, at) || closerLine(rows, at))
        return false;
    return openText(trimText(rows, at)) || openNext(rows, at);
}

bool controlHead(const QList<DiffRow> &rows, int at)
{
    static const char *const kWords[] = {"if",    "elsif",  "elif",    "else",  "unless", "while",
                                         "until", "for",    "foreach", "switch", "case",  "when",
                                         "catch", "rescue", "ensure",  "begin", "loop",   "match",
                                         "try",   "except", "finally", "with",  "guard",  nullptr};
    return listed(firstWord(trimText(rows, at)), kWords);
}
