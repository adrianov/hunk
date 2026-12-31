// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GoNav.hpp"

#include "SyntaxRule.hpp"

void goWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out,
            QHash<QString, QList<LangDef>> *uses, const QStringList *names)
{
    GoNote note;
    note.out = out;
    note.uses = uses;
    note.names = names;
    note.lines = &lines;
    note.path = path;
    for (int line = 1; line <= lines.size(); ++line)
        goRead(&note, line);
}
