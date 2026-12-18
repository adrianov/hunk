// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

class QAbstractItemView;
class QComboBox;
class QLineEdit;
class QPoint;

struct GitResult;

void showRefText(QComboBox *box);
void setRefEnabled(QComboBox *box, bool on);
void fitRefBox(QComboBox *box);
void fillRefBoxes(QComboBox *base, QComboBox *head, const GitResult &result);
void takeRefs(bool *typed, const QString &baseText, const QString &headText, const QString &baseApplied,
              const QString &headApplied, QString *base, QString *head, bool *follow);
void watchRefFilter(QComboBox *box);
bool refFieldMenu(QLineEdit *edit, const QPoint &global);
void armRefList(QAbstractItemView *popup);
