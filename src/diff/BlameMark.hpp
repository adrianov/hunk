// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

class QTextBrowser;
class QWidget;

// Markdown body of the blame card, measured at the same scale as the app text.
QTextBrowser *blameBrowser(QWidget *parent);
void showBlameMarkdown(QTextBrowser *text, const QString &message, int wide, int high);
