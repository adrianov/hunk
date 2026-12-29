// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

class QFrame;
class QTextBrowser;
class QWidget;

// Markdown body of the blame card, styled to the app type and the compact hover scale.
QTextBrowser *blameBrowser(QWidget *parent);
QFrame *blameRule(QWidget *parent);
void showBlameMarkdown(QTextBrowser *text, QFrame *rule, const QString &message, int wide, int high);
