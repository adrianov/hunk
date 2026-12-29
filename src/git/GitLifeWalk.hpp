// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QHash>
#include <QString>

QHash<QString, FileLife> walkLife(const QString &root, const QString &rev, QHash<QString, QString> hist);
