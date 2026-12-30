// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "NibRead.hpp"

#include <QStringList>

// Note-level line builders over a decoded nib archive.

// Summary and owner lines: the archive header plus the class behind NSRoot.
void nibSummary(const BplNode &data, int count, const QList<BplNode> &objects, QStringList *out);

// Outlet/action connector lines plus a bindings count.
void nibConnectLines(const BplNode &data, const QList<BplNode> &objects, QStringList *out);
