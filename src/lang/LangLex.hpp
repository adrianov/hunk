// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "SyntaxRule.hpp"

#include <QString>

// The line with literals and /* */ comment text blanked and the // comment
// cut. `raw` carries an open backquote and `block` an open comment across
// lines, so a name inside either never counts. A comment may open after code
// on the line.
QString langCode(const QString &line, bool *raw = nullptr, bool *block = nullptr);

// True when [at, end) is a whole word under `word`.
bool langWordEdge(const QString &code, int at, int end, bool (*word)(QChar));
