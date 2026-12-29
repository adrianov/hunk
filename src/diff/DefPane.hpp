// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QWidget>

class QLabel;
class DefCode;

// Comment as Markdown, then the definition in diff colors.
class DefPane : public QWidget {
public:
    explicit DefPane(QWidget *parent = nullptr);
    void showDef(const QString &note, const QString &code, const QString &path, const QFont &font, int cap, int barW);

private:
    void fill(const QFont &font, const QString &path, const QString &note, const QString &code, int cap, int barW);

    QLabel *m_note = nullptr;
    DefCode *m_code = nullptr;
};
