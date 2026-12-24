// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

// Fill syntax spans on each row from the file path.
void highlightFile(FileDiff *file);
void highlightDoc(DiffDoc *doc);
