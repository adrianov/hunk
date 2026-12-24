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

void DiffCanvas::takePane(const QAction *picked, QAction *copy, QAction *diff, QAction *find, const QString &query,
                          QAction *revert, int file, const QList<RevertPick> &picks)
{
    if (picked == copy)
        copyMarked();
    else if (picked == diff)
        copyDiff();
    else if (find && picked == find)
        emit searchRequested(query);
    else if (revert && picked == revert)
        emit revertRequested(file, picks);
}

QAction *DiffCanvas::addTextSearch(QMenu *menu, QString *query)
{
    *query = markedText().trimmed().section(QLatin1Char('\n'), 0, 0).trimmed();
    QAction *find = menu->addAction(QStringLiteral("Find Selected Text in Files"));
    find->setEnabled(!query->isEmpty());
    return find;
}

QString DiffCanvas::menuPath(const QPoint &global) const
{
    const QPoint local = viewport()->mapFromGlobal(global);
    const int scroll = verticalScrollBar()->value();
    const int y = stickyZone(local.y(), scroll) ? scroll : local.y() + scroll;
    const int file = viewport()->rect().contains(local) ? fileAt(y) : -1;
    if (file < 0 || file >= m_doc.files.size())
        return {};
    return m_doc.files.at(file).path();
}

void DiffCanvas::runPaneMenu(QMenu *menu, QAction *copy, QAction *diff, const QPoint &global)
{
    QString query;
    QAction *find = addTextSearch(menu, &query);
    int file = -1;
    QList<RevertPick> picks;
    QAction *revert = prepareRevert(menu, global, &file, &picks);
    const QString path = menuPath(global);
    QAction *blame = addBlameAction(menu, path);
    QAction *picked = menu->exec(global);
    if (blame && picked == blame) {
        emit blameRequested(path);
        return;
    }
    takePane(picked, copy, diff, find, query, revert, file, picks);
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
