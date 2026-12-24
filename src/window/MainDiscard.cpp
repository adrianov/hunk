// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitDetail.hpp"
#include "GitRepo.hpp"
#include "MainSeen.hpp"
#include "ReviewStore.hpp"
#include "Syntax.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QMessageBox>
#include <QMenu>
#include <QPushButton>
#include <QStatusBar>
#include <QTreeWidget>

namespace {

void addDiscardPath(QStringList *paths, const QString &path)
{
    if (path.isEmpty() || path == QLatin1String("/dev/null") || paths->contains(path))
        return;
    paths->append(path);
}

struct DiscardPick {
    QStringList shown;
    QStringList paths;
};

void takeFilePaths(DiscardPick *pick, const FileDiff &file)
{
    if (file.opened)
        return;
    const QString shown = file.path();
    if (!shown.isEmpty() && !pick->shown.contains(shown))
        pick->shown.append(shown);
    addDiscardPath(&pick->paths, file.oldPath);
    addDiscardPath(&pick->paths, file.newPath);
}

void collectDiscard(DiscardPick *pick, const QTreeWidgetItem *item, const DiffDoc &doc)
{
    if (item->isSelected()) {
        const int file = item->data(0, Qt::UserRole).toInt();
        if (file >= 0 && file < doc.files.size())
            takeFilePaths(pick, doc.files.at(file));
    }
    for (int index = 0; index < item->childCount(); ++index)
        collectDiscard(pick, item->child(index), doc);
}

DiscardPick hitDiscard(const QTreeWidgetItem *hit, const DiffDoc &doc)
{
    DiscardPick pick;
    if (!hit)
        return pick;
    const int file = hit->data(0, Qt::UserRole).toInt();
    if (file >= 0 && file < doc.files.size())
        takeFilePaths(&pick, doc.files.at(file));
    return pick;
}

DiscardPick multiDiscard(const QTreeWidget *tree, const DiffDoc &doc)
{
    DiscardPick pick;
    for (int index = 0; index < tree->topLevelItemCount(); ++index)
        collectDiscard(&pick, tree->topLevelItem(index), doc);
    return pick;
}

DiscardPick discardTargets(const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos)
{
    QTreeWidgetItem *hit = tree->itemAt(pos);
    if (!hit)
        return {};
    if (!hit->isSelected() || tree->selectedItems().size() < 2)
        return hitDiscard(hit, doc);
    return multiDiscard(tree, doc);
}

bool confirmDiscard(QWidget *parent, const QStringList &shown)
{
    const QString text = shown.size() == 1
        ? QStringLiteral("Discard all changes to \"%1\"?").arg(shown.constFirst())
        : QStringLiteral("Discard all changes to %1 selected files?").arg(shown.size());
    QMessageBox box(QMessageBox::Warning, QStringLiteral("Discard Changes"), text, QMessageBox::NoButton, parent);
    auto *go = box.addButton(QStringLiteral("Discard Changes"), QMessageBox::DestructiveRole);
    box.setDefaultButton(box.addButton(QMessageBox::Cancel));
    box.exec();
    return box.clickedButton() == go;
}

} // namespace

void MainWindow::armDiscardRev(const GitResult &result)
{
    m_discardRev = discardSource(static_cast<DiffMode>(m_mode->currentIndex()), result.worktree, result.leftRev);
    m_leftRev = result.leftRev;
    m_rightRev = result.rightRev;
    m_diff->setRevertOn(!m_discardRev.isEmpty());
}

QAction *MainWindow::discardMenuAction(QMenu *menu, const QPoint &pos)
{
    if (m_discardRev.isEmpty())
        return nullptr;
    const DiscardPick pick = discardTargets(m_tree, m_doc, pos);
    if (pick.paths.isEmpty())
        return nullptr;
    QAction *action = menu->addAction(QStringLiteral("Discard Changes"));
    action->setData(pick.paths);
    action->setProperty("shown", pick.shown);
    return action;
}

void MainWindow::takeDiscard(QAction *action)
{
    if (!action || !confirmDiscard(this, action->property("shown").toStringList()))
        return;
    discardFiles(action->data().toStringList());
}

void MainWindow::revertSelection(int file, const QList<RevertPick> &picks)
{
    if (m_discardRev.isEmpty() || file < 0 || file >= m_doc.files.size() || picks.isEmpty())
        return;
    QString error;
    if (!revertFile(m_root, m_leftRev, m_rightRev, m_doc.files.at(file), picks, &error)) {
        statusBar()->showMessage(error);
        return;
    }
    showReverted(file);
}

bool MainWindow::takeReverted(int file, FileDiff *next)
{
    QString error;
    return loadReverted(m_root, m_leftRev, m_rightRev, m_doc.files.at(file), next, &error) && !next->rows.isEmpty();
}

void MainWindow::paintReverted(int file, FileDiff next)
{
    next.opened = m_doc.files.at(file).opened;
    DiffDoc one;
    one.files.append(next);
    highlightDoc(&one);
    m_doc.files[file] = one.files.constFirst();
    applySeen(&m_doc, m_seen);
    m_diff->setFile(file, m_doc.files.at(file));
    m_store->sync(m_doc, m_cleanup->isChecked());
    rebuildTree();
    pushNoteKeys();
    updateStatus();
}

void MainWindow::showReverted(int file)
{
    FileDiff next;
    if (takeReverted(file, &next)) {
        paintReverted(file, next);
        return;
    }
    m_appliedStamp.clear();
    reloadQuiet();
}

void MainWindow::discardFiles(const QStringList &paths)
{
    if (m_root.isEmpty() || m_discardRev.isEmpty() || paths.isEmpty())
        return;
    QString error;
    if (!discardPaths(m_root, m_discardRev, paths, &error)) {
        statusBar()->showMessage(error);
        return;
    }
    reloadFresh();
}
