// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QByteArray>

// False when the bytes are a JPEG with no image frame.
bool jpegReady(const QByteArray &bytes);
