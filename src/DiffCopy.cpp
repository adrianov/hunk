// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QScrollBar>

namespace {

bool keepsCopy(QWidget *focus)
{
    for (QWidget *widget = focus; widget; widget = widget->parentWidget()) {
        if (qobject_cast<QLineEdit *>(widget) || qobject_cast<QPlainTextEdit *>(widget))
            return true;
        if (widget->inherits("QWebEngineView"))
            return true;
    }
    return false;
}

} // namespace

void DiffCanvas::copyMarked()
{
    const QString text = markedText();
    if (text.isEmpty())
        return;
    QGuiApplication::clipboard()->setText(text);
}

void DiffCanvas::setRevertOn(bool on)
{
    m_revertOn = on;
}

const DiffCanvas::Band *DiffCanvas::menuBand(const QPoint &global) const
{
    const QPoint local = viewport()->mapFromGlobal(global);
    const int scroll = verticalScrollBar()->value();
    if (stickyZone(local.y(), scroll))
        return nullptr;
    return bandAt(local.y() + scroll);
}

QList<RevertPick> DiffCanvas::revertAsk(const QPoint &global, int *file) const
{
    const Band *band = menuBand(global);
    if (!band || band->kind != Band::Row || band->file < 0 || band->file >= m_doc.files.size())
        return {};
    *file = band->file;
    TextMark from;
    TextMark to;
    const bool marked = markEnds(&from, &to) && from.file == band->file;
    return revertPicks(m_doc.files.at(band->file).rows, band->row, marked, from.row, from.pos, to.row, to.pos, from.old);
}

QAction *DiffCanvas::prepareRevert(QMenu *menu, const QPoint &global, int *file, QList<RevertPick> *picks)
{
    if (!m_revertOn)
        return nullptr;
    menu->addSeparator();
    *picks = revertAsk(global, file);
    QAction *action = menu->addAction(QStringLiteral("Revert Selection"));
    action->setEnabled(!picks->isEmpty());
    return action;
}

void DiffCanvas::takePane(const QAction *picked, QAction *copy, QAction *diff, QAction *revert, int file,
                          const QList<RevertPick> &picks)
{
    if (picked == copy)
        copyMarked();
    else if (picked == diff)
        copyDiff();
    else if (revert && picked == revert)
        emit revertRequested(file, picks);
}

void DiffCanvas::runPaneMenu(QMenu *menu, QAction *copy, QAction *diff, const QPoint &global)
{
    int file = -1;
    QList<RevertPick> picks;
    QAction *revert = prepareRevert(menu, global, &file, &picks);
    takePane(menu->exec(global), copy, diff, revert, file, picks);
}

void DiffCanvas::copyDiff()
{
    const QString text = markedDiff();
    if (text.isEmpty())
        return;
    QGuiApplication::clipboard()->setText(text);
}

bool DiffCanvas::paneFocus() const
{
    const QWidget *focus = QApplication::focusWidget();
    return focus == this || focus == viewport();
}

bool DiffCanvas::selectPress(const QKeyEvent *key)
{
    if (key->isAutoRepeat() || !key->matches(QKeySequence::SelectAll) || !paneFocus())
        return false;
    selectAll();
    return true;
}

bool DiffCanvas::paneKey(const QKeyEvent *key)
{
    if (copyPress(key) || selectPress(key))
        return true;
    return movePress(key);
}

bool DiffCanvas::copyPress(const QKeyEvent *key)
{
    if (key->isAutoRepeat() || !key->matches(QKeySequence::Copy) || markedText().isEmpty())
        return false;
    if (keepsCopy(QApplication::focusWidget()))
        return false;
    copyMarked();
    return true;
}

void DiffCanvas::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    QAction *copy = menu.addAction(QStringLiteral("Copy"));
    copy->setShortcut(QKeySequence::Copy);
    copy->setEnabled(!markedText().isEmpty());
    QAction *diff = menu.addAction(QStringLiteral("Copy Diff"));
    diff->setEnabled(!markedDiff().isEmpty());
    runPaneMenu(&menu, copy, diff, event->globalPos());
    event->accept();
}
