// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>
#include <QStringList>

// VCR cassette files for the name under the column, such as payments/success in a spec.
QStringList vcrCassettes(const QString &doc, const QString &text, int column, const QString &pathWord);
