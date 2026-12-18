// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainRef.hpp"

#include "GitRepo.hpp"

#include <QComboBox>
#include <QLineEdit>

namespace {

bool sameRef(const QComboBox *box, const QStringList &items, const QString &selected)
{
    if (box->count() != items.size() || box->currentText() != selected)
        return false;
    for (int index = 0; index < items.size(); ++index) {
        if (box->itemText(index) != items.at(index))
            return false;
    }
    return true;
}

void selectRef(QComboBox *box, const QStringList &items, const QString &selected)
{
    if (sameRef(box, items, selected))
        return;
    const QString typed = box->currentText();
    box->clear();
    box->addItems(items);
    if (!selected.isEmpty())
        box->setCurrentText(selected);
    else if (!typed.isEmpty())
        box->setCurrentText(typed);
    fitRefBox(box);
}

} // namespace

void fillRefBoxes(QComboBox *base, QComboBox *head, const GitResult &result)
{
    if (result.mode == DiffMode::Today) {
        selectRef(base, {result.leftLabel}, result.leftLabel);
        selectRef(head, {result.rightLabel}, result.rightLabel);
    } else {
        selectRef(base, result.bases, result.baseRef);
        selectRef(head, result.branches, result.headRef);
    }
}

void takeRefs(bool *typed, const QString &baseText, const QString &headText, const QString &baseApplied,
              const QString &headApplied, QString *base, QString *head, bool *follow)
{
    const bool useText = *typed;
    *typed = false;
    *base = useText ? baseText : baseApplied;
    *head = useText ? headText : headApplied;
    *follow = !useText || *head == headApplied;
}
