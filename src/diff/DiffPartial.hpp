// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>
#include <QStringList>

// Rails partial files for the name under the column, such as shared/item in a view or an admin render.
QStringList railsPartials(const QString &doc, const QString &text, int column, const QString &pathWord);
