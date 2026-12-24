// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QHash>
#include <QString>
#include <QStringList>

// One locale tree node: either a mapping of children or a leaf with the stored text.
struct I18nNode {
    QHash<QString, I18nNode> kids;
    QString value;
    int line = 0;
};

// The leading spaces of a line; YAML forbids tabs, so anything else counts as one.
int indentOf(const QString &line);

// The body lines of a `|` or `>` block: everything more indented than its key.
QString blockBody(const QStringList &lines, int at, int indent, bool fold, int *consumed);

// A scalar as YAML stores it: quoted forms unwrap, a plain form drops its comment.
QString plainValue(const QString &value);

bool isBlockHeader(const QString &value);

// Parses a locale file: nested mappings, quoted or plain scalars, and `|` / `>` blocks.
// Sequence items carry no keys, so their lines are skipped.
I18nNode parseLocale(const QStringList &lines);

// Reads a quoted literal from `at` (the quote) into `key`, setting `end` past the closing quote.
bool quotedAt(const QString &text, int at, QString *key, int *end);
