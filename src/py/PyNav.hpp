// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QChar>
#include <QHash>
#include <QStringList>

// Pieces of the Python hover layer. A call opens the def that defines it.
// A class opens its definition. A module constant or a class attribute opens
// its assignment. The definition opens a use.

// The triple-quoted string state that a line of Python continues.
struct PyText {
    bool inside = false;
    QChar mark;
};

bool pyWord(QChar ch);
// One line with string literals blanked and the "#..." comment dropped.
// `text` carries the triple-quoted state across the lines of a file.
QString pyCode(const QString &raw, PyText *text);
// The docstring below the def, or the comment lines above it.
QString pyComment(const QStringList &lines, int line, int head);
// The name a line declares for def, async def, or class, and its frame kind.
// Empty when the line declares no def or class.
QString pyDeclName(const QString &code, char *kind);
// The name of a `name = ...` or `name: Type = ...` at the head of the line.
QString pyAssignName(const QString &code);
void pyWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out);
void pyUses(const QStringList &lines, const QString &path, const QStringList &names,
            QHash<QString, QList<LangDef>> *out);
LangDef pyUse(const LangSpot &spot);
