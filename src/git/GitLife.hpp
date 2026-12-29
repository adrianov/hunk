// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QSet>
#include <QString>
#include <QStringList>

FileLife parseLife(const QString &log);
QSet<QString> lifeDirty(const QString &status, const QStringList &fresh, bool staged);
// Git history of each file at the shown revisions. `prior` paths are read at `leftRev`.
// `stamp` caches the walk until the worktree stamp changes. `dirty` is the stamp's changed paths.
void fillLife(DiffDoc *doc, const QString &root, const QString &leftRev, const QString &rightRev,
              const QSet<QString> &prior = {}, const QString &stamp = {}, const QSet<QString> &dirty = {});
