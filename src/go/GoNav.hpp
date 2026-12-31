// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QHash>
#include <QStringList>

// Pieces of the Go hover layer. A call opens the func that defines it. A type
// opens its definition. A package var, const, field, or alias opens its
// declaration. A method opens the func its receiver type owns. The definition
// opens a use.


// One walked file: the defs and optional uses it notes, with its frame stack
// and the def whose signature spans lines.
struct GoNote {
    QHash<QString, QList<LangDef>> *out = nullptr;
    QHash<QString, QList<LangDef>> *uses = nullptr;
    const QStringList *names = nullptr;
    const QStringList *lines = nullptr;
    QString path;
    QList<LangFrame> stack;
    bool block = false;
    bool hold = false;
    bool cont = false;
    char kind = 0;
    QString name;
    QString owner;
    int line = 0;
    int depth = 0;
    QString sig;
    bool raw = false;
};

bool goWord(QChar ch);
// The first non-space index at or after `at`.
int goSkip(const QString &code, int at);
// True between a name's edge and the next word character.
bool goWordEdge(const QString &code, int at, int end);
// The identifier starting at `at`.
QString goIdentAt(const QString &code, int at);
// One of the words a declaration may not be named.
bool goReserved(const QString &word);
// The line's open parens minus its close parens.
int goParens(const QString &code);
// The doc comment above the decl: the // block right above it, first paragraph.
QString goComment(const QStringList &lines, int line);
// The name a line declares for func, type, var, const, a struct or interface
// body member, or a group entry, with its kind and the owner its receiver or
// type body gives. Empty when the line declares nothing.
QString goDeclName(const QString &code, const LangFrame &top, char *kind, QString *owner);
// Records the line's def and updates the frame stack. Returns the declared name.
QString goFresh(GoNote *note, int line, const QString &code, const QString &trimmed);
void goRead(GoNote *note, int line);
void goWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out,
            QHash<QString, QList<LangDef>> *uses = nullptr, const QStringList *names = nullptr);
void goUsesNote(const QStringList &lines, const QString &path, const QStringList &names,
                QHash<QString, QList<LangDef>> *uses);
LangDef goUse(const LangSpot &spot);
