// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

// Turns a man page into HTML with mandoc, tagged with source lines.
QString manHtml(const QString &source);
