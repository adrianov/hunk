// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

QString manText(const QString &text, QString *font);
QString manFont(const QString &text, QChar font, QString *state);
QChar manAlt(const QString &macro, int index);
bool manFontMacro(const QString &macro);
