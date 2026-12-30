// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "BinRead.hpp"

#include <QString>

// Caption text for binary bands and file headings.
QString binSize(qint64 bytes);
QString binCaption(const BinSide &side);
// Size for the file heading. Both sides when they differ.
QString binInfo(const BinSides &bins);
