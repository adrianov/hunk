// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QHash>
#include <QStringList>
#include <QVector>

// Pieces of the JS hover layer. A call opens the function that has a body.
// A class opens its definition. A const, let, or var opens its declaration.
// A shorthand method or property opens it inside its class or object. The
// definition opens a use. In .html and .vue only the <script> regions count.


// One walked file: the defs and optional uses it notes, with its frame stack.
struct JsNote {
    QHash<QString, QList<LangDef>> *out = nullptr;
    QHash<QString, QList<LangDef>> *uses = nullptr;
    const QStringList *names = nullptr;
    const QStringList *lines = nullptr;
    QString path;
    QList<LangFrame> stack;
    bool block = false;
    bool raw = false;
    // A method or class whose brace sits on a later line holds its pending
    // signature until that line arrives.
    bool hold = false;
    char kind = 0;
    QString name;
    QString sig;
};

bool jsWord(QChar ch);
// True between a name's edge and the next word character.
bool jsWordEdge(const QString &code, int at, int end);
// The identifier starting at `at`.
QString jsIdentAt(const QString &code, int at);
// One of the words a declaration may not be named.
bool jsReserved(const QString &word);
// The line with string literals blanked and the // comment cut.
QString jsComment(const QStringList &lines, int line);
// Per line of an HTML file, whether the script region holds code there.
QVector<char> jsScriptLines(const QStringList &lines);
// The name a line declares for function, class, const/let/var, or a shorthand
// method or property inside a class or object, and its frame kind. Empty when
// the line declares nothing.
QString jsDeclName(const QString &code, const LangFrame &top, char *kind);
// Every object-literal key on the line: ident followed by a colon.
QStringList jsPropKeys(const QString &code);
// A shorthand method or property inside a class or object body.
QString jsShortName(const QString &code, const LangFrame &top, char *kind);
// Records the line's def and updates the frame stack. Returns the declared name.
QString jsFresh(JsNote *note, int line, const QString &code, const QString &trimmed);
void jsRead(JsNote *note, int line);
void jsWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out,
            QHash<QString, QList<LangDef>> *uses = nullptr, const QStringList *names = nullptr);
void jsUsesNote(const QStringList &lines, const QString &path, const QStringList &names,
                QHash<QString, QList<LangDef>> *uses);
LangDef jsUse(const LangSpot &spot);
