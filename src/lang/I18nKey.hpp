// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

// The translation key under the cursor when it is the first argument of an I18n.t or
// I18n.translate call, as a quoted string or a symbol; empty otherwise. `pos` is the
// 0-based character index under the cursor.
QString i18nKeyAt(const QString &text, int pos);

// The locale entry a translation key points at.
struct I18nDef {
    QString path;
    int line = 0;
    QString text;

    bool found() const { return line > 0 && !path.isEmpty(); }
};

// Resolves `key` against config/locales under `root`. The default locale declared in
// config/application.rb wins, then the rest; within one locale the last file that
// defines the key wins, the way Rails loads its locale files. Safe from any thread;
// a per-root snapshot is validated against the config/locales and application.rb
// modification times, so a hover reads memory and the disk is touched on change only.
I18nDef i18nDef(const QString &root, const QString &key);

// Drops the per-root locale snapshot, so the next resolution re-reads the repository.
// A reload of the diff calls this when the repository changed.
void i18nForget(const QString &root);
