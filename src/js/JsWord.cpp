// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "JsNav.hpp"

#include "LangLex.hpp"

#include "SyntaxRule.hpp"

bool jsWord(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('$');
}

bool jsWordEdge(const QString &code, int at, int end)
{
    return langWordEdge(code, at, end, jsWord);
}

QString jsIdentAt(const QString &code, int at)
{
    int end = at;
    while (end < code.size() && jsWord(code.at(end)))
        ++end;
    return code.mid(at, end - at);
}

bool jsReserved(const QString &word)
{
    static const char *const words[] = {"break", "case", "catch", "continue", "default", "delete", "do", "else",
                                        "finally", "for", "if", "in", "instanceof", "new", "of", "return", "switch",
                                        "throw", "try", "typeof", "void", "while", "await", "yield", nullptr};
    for (const char *const *item = words; *item; ++item) {
        if (word == QLatin1String(*item))
            return true;
    }
    return false;
}


QString jsComment(const QStringList &lines, int line)
{
    QStringList notes;
    for (int at = line - 1; at >= 1; --at) {
        const QString trimmed = lines.at(at - 1).trimmed();
        if (trimmed.isEmpty()) {
            if (notes.isEmpty())
                continue;
            break;
        }
        if (!trimmed.startsWith(QLatin1String("//")))
            break;
        notes.prepend(lines.at(at - 1));
    }
    return notes.join(QLatin1Char('\n'));
}

namespace {

// A script tag opens at a word boundary, so <scripts> stays markup.
int jsTagAt(const QString &text, const QLatin1String tag, int from)
{
    for (int at = text.indexOf(tag, from, Qt::CaseInsensitive); at >= 0;
         at = text.indexOf(tag, at + 1, Qt::CaseInsensitive)) {
        if (at + tag.size() >= text.size())
            return at;
        const QChar next = text.at(at + tag.size());
        if (next.isSpace() || next == QLatin1Char('>') || next == QLatin1Char('/'))
            return at;
    }
    return -1;
}

} // namespace

// Mask of a line inside a region: 1 while code, 0 when the closing tag line ends it.
char jsRegionLine(const QString &text, bool *inside)
{
    const int close = jsTagAt(text, QLatin1String("</script"), 0);
    if (close < 0)
        return 1;
    *inside = false;
    return text.left(close).trimmed().isEmpty() ? 0 : 1;
}

// Marks a <script> opening line whose own trailing code must be walked, and
// closes the region when the closing tag shares the line.
void jsScriptOpen(QVector<char> *mask, int i, const QString &text, bool *inside)
{
    const int open = jsTagAt(text, QLatin1String("<script"), 0);
    if (open < 0)
        return;
    *inside = true;
    const QString rest = text.mid(htmlTagEnd(text, open));
    const int close = jsTagAt(rest, QLatin1String("</script"), 0);
    // Code may share the opening line: <script>var x = 1;</script>.
    if (!(close < 0 ? rest : rest.left(close)).trimmed().isEmpty())
        (*mask)[i] = 1;
    if (close >= 0)
        *inside = false;
}

QVector<char> jsScriptLines(const QStringList &lines)
{
    QVector<char> mask(lines.size(), 0);
    bool inside = false;
    for (int i = 0; i < lines.size(); ++i) {
        if (inside)
            mask[i] = jsRegionLine(lines.at(i), &inside);
        else
            jsScriptOpen(&mask, i, lines.at(i), &inside);
    }
    return mask;
}
