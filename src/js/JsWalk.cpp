// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "JsNav.hpp"

#include "SyntaxRule.hpp"

void jsWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out,
            QHash<QString, QList<LangDef>> *uses, const QStringList *names)
{
    JsNote note;
    note.out = out;
    note.uses = uses;
    note.names = names;
    note.lines = &lines;
    note.path = path;
    const QVector<char> mask = langFor(path) == Lang::Html ? jsScriptLines(lines) : QVector<char>();
    for (int line = 1; line <= lines.size(); ++line) {
        if (!mask.isEmpty() && !mask.at(line - 1))
            continue;
        jsRead(&note, line);
    }
}
