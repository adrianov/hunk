// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "NibRead.hpp"

#include <QHash>
#include <QStringList>

// The view-tree half of nib reading: walks the objectdata payload of a keyed
// archive once its UIDs are plain object-table indexes.

// Object names from the parallel NSObjectsKeys/NSObjectsValues lists.
QHash<int, QString> nibNames(const BplNode &data, const QList<BplNode> &objects);

// Child→parent links from NSSuperview and window NSWindowView fields.
QHash<int, int> nibParents(const QList<BplNode> &objects);

// View/window roots that no other object claims as a child.
QList<int> nibTops(const QList<BplNode> &objects, const QHash<int, int> &parents);

// The view hierarchy under one root, indented, names when known.
void nibTreeLines(const QList<BplNode> &objects, const QHash<int, int> &parents, const QHash<int, QString> &names,
                  int start, const QString &indent, QStringList *out);

// The indented view trees of every root of the objectdata payload.
void nibTreeBlock(const BplNode &data, const QList<BplNode> &objects, QStringList *out);
