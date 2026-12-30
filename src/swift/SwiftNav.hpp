// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QHash>
#include <QStringList>

// Pieces of the Swift hover layer. A call opens the function that has a body.
// A type or typealias opens its definition. A stored property or global opens
// its declaration. The definition opens a use.

struct SwiftFrame {
    char kind = 0; // 't' type, 'f' function, 'c' other scope
    QString name;
};

bool swiftWord(QChar ch);
QString swiftComment(const QStringList &lines, int line);
// The name a line declares for func, init, deinit, a type, a typealias, or a stored
// property, and its frame kind. Empty when the line declares nothing.
QString swiftDeclName(const QString &code, char *kind);
void swiftPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
               const QString &comment, const QString &signature, const QString &owner);
void swiftWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out);
void swiftUses(const QStringList &lines, const QString &path, const QStringList &names,
               QHash<QString, QList<LangDef>> *out);
LangDef swiftUse(const LangSpot &spot);
