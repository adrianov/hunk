// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GoNav.hpp"

#include "LangLex.hpp"

#include "SyntaxRule.hpp"


bool goWord(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

int goSkip(const QString &code, int at)
{
    while (at < code.size() && code.at(at).isSpace())
        ++at;
    return at;
}

bool goWordEdge(const QString &code, int at, int end)
{
    return langWordEdge(code, at, end, goWord);
}

QString goIdentAt(const QString &code, int at)
{
    int end = at;
    while (end < code.size() && goWord(code.at(end)))
        ++end;
    return code.mid(at, end - at);
}

bool goReserved(const QString &word)
{
    static const char *const words[] = {"break", "case", "chan", "continue", "default", "defer", "else",
                                        "fallthrough", "for", "go", "goto", "if", "import", "map", "package",
                                        "range", "return", "select", "switch", nullptr};
    for (const char *const *item = words; *item; ++item) {
        if (word == QLatin1String(*item))
            return true;
    }
    return false;
}

// The line's open parens minus its close parens.
int goParens(const QString &code)
{
    int parens = 0;
    for (const QChar ch : code) {
        if (ch == QLatin1Char('('))
            ++parens;
        else if (ch == QLatin1Char(')'))
            --parens;
    }
    return parens;
}


// A bare `//` line: paragraph break inside a doc block.
bool goBare(const QString &trimmed)
{
    return trimmed == QLatin1String("//") || trimmed == QLatin1String("// ");
}

// The // doc block right above the decl, first paragraph only. A bare `//`
// line ends the paragraph, a non-comment line ends the comment.
QString goComment(const QStringList &lines, int line)
{
    QStringList notes;
    for (int at = line - 1; at >= 1; --at) {
        const QString trimmed = lines.at(at - 1).trimmed();
        if (goBare(trimmed) ? !notes.isEmpty() : !trimmed.startsWith(QLatin1String("//")))
            break;
        if (!goBare(trimmed))
            notes.prepend(trimmed);
    }
    return notes.join(QLatin1Char('\n'));
}
