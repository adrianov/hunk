// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

// Obsidian wiki links: the `[[target]]` under the column, resolved to a file
// under the root. Aliases (`[[Note|alias]]`) and headings (`[[Note#Part]]`)
// strip to the plain target. An embed (`![[Note]]`) names the same target.

// The raw target text under the column, stripped of alias and heading. Empty
// when the column is not inside a wiki link.
QString wikiTarget(const QString &text, int column);

// The wiki target as a file under the root: beside the document, then from
// the root, then by matching the file name anywhere under the root. Empty
// when nothing matches.
QString wikiResolve(const QString &root, const QString &doc, const QString &target);
