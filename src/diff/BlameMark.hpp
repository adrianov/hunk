// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

class QColor;
class QLabel;
class QTextBrowser;
class QWidget;

// Plain header labels and Markdown body, measured at the same scale as the app text.
void setBlameLabel(QLabel *label, const QString &text, const QColor &ink, int width = 0);
QTextBrowser *blameBrowser(QWidget *parent);
void showBlameMarkdown(QTextBrowser *text, const QString &message, int wide, int high);
