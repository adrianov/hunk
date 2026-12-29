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
// The walk is cached by root and resolved revisions until a shown file is missing from it.
void fillLife(DiffDoc *doc, const QString &root, const QString &leftRev, const QString &rightRev,
              const QSet<QString> &prior = {});
