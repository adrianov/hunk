// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QString>

// Colors a definition snippet the way its home file would, embedded regions included.
FileDiff colorDefSnippet(const QString &text, const QString &path);
