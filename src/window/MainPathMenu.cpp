// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include <QClipboard>
#include <QDir>
#include <QGuiApplication>
#include <QMenu>
#include <QSet>
#include <QTreeWidget>

namespace {

QString itemPath(const QTreeWidgetItem *item, const DiffDoc &doc)
{
    const int file = item->data(0, Qt::UserRole).toInt();
    if (file >= 0 && file < doc.files.size())
        return doc.files.at(file).path();
    const QString hit = item->data(0, Qt::UserRole + 3).toString();
    if (!hit.isEmpty())
        return hit;
    if (item->parent())
        return {};
    const QString folder = item->text(0);
    return folder == QLatin1String("(root)") ? QStringLiteral(".") : folder;
}

void collectPicked(QStringList *paths, const QTreeWidgetItem *item, const DiffDoc &doc)
{
    if (item->isSelected()) {
        const QString path = itemPath(item, doc);
        if (!path.isEmpty())
            paths->append(path);
    }
    for (int index = 0; index < item->childCount(); ++index)
        collectPicked(paths, item->child(index), doc);
}

QString listedPath(const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos)
{
    QTreeWidgetItem *hit = tree->itemAt(pos);
    if (!hit)
        return {};
    if (!hit->isSelected() || tree->selectedItems().size() < 2)
        return itemPath(hit, doc);
    QStringList paths;
    for (int index = 0; index < tree->topLevelItemCount(); ++index)
        collectPicked(&paths, tree->topLevelItem(index), doc);
    return paths.join(QLatin1Char('\n'));
}

bool menuFolder(const QTreeWidgetItem *hit, QString *folder)
{
    if (!hit || hit->data(0, Qt::UserRole).toInt() != -1)
        return false;
    if (!hit->data(0, Qt::UserRole + 3).toString().isEmpty())
        return false;
    const QString name = hit->text(0);
    *folder = name == QLatin1String("(root)") ? QString() : name;
    return true;
}

QAction *dirToggle(QMenu *menu, QTreeWidgetItem *hit, const QSet<QString> &fullDirs, QString *folder)
{
    if (!menuFolder(hit, folder))
        return nullptr;
    return menu->addAction(fullDirs.contains(*folder) ? QStringLiteral("Hide Unchanged Files")
                                                      : QStringLiteral("Show All Files in the Directory"));
}

void nameAction(QAction *action, const char *name)
{
    if (action)
        action->setObjectName(QLatin1String(name));
}

QString fullListed(const QString &root, const QString &listed)
{
    QStringList full;
    const QDir dir(root);
    for (const QString &path : listed.split(QLatin1Char('\n')))
        full.append(QDir::cleanPath(dir.filePath(path)));
    return full.join(QLatin1Char('\n'));
}

bool copyListed(const QAction *picked, const QString &path, const QString &root)
{
    const QString name = picked->objectName();
    if (name == QLatin1String("copyPath"))
        QGuiApplication::clipboard()->setText(path);
    else if (name == QLatin1String("copyFull"))
        QGuiApplication::clipboard()->setText(fullListed(root, path));
    else
        return false;
    return true;
}

void addCopyActions(QMenu *menu)
{
    nameAction(menu->addAction(QStringLiteral("Copy Relative Path")), "copyPath");
    nameAction(menu->addAction(QStringLiteral("Copy Full Path")), "copyFull");
}

} // namespace

void addCopyDiff(QMenu *menu, const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos);
bool copyPickedDiff(const QAction *picked, const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos);

void MainWindow::takePathAction(QAction *picked, const QString &path, const QString &folder)
{
    if (copyListed(picked, path, m_root))
        return;
    if (picked->objectName() == QLatin1String("dirToggle"))
        toggleDirFiles(folder);
    else if (picked->objectName() == QLatin1String("discard"))
        takeDiscard(picked);
    else if (picked->objectName() == QLatin1String("blame"))
        takeBlame(picked);
}

void MainWindow::finishPathMenu(QMenu *menu, const QPoint &pos, const QString &path, const QString &folder)
{
    QAction *picked = menu->exec(m_tree->viewport()->mapToGlobal(pos));
    if (!picked)
        return;
    if (picked->objectName() == QLatin1String("review"))
        hideReviewedFiles(picked->data().toStringList());
    else if (!copyPickedDiff(picked, m_tree, m_doc, pos))
        takePathAction(picked, path, folder);
}

void MainWindow::filePathMenu(const QPoint &pos)
{
    QTreeWidgetItem *hit = m_tree->itemAt(pos);
    const QString path = listedPath(m_tree, m_doc, pos);
    if (path.isEmpty())
        return;
    QMenu menu(m_tree);
    QString folder;
    addCopyActions(&menu);
    addCopyDiff(&menu, m_tree, m_doc, pos);
    nameAction(reviewMenuAction(&menu, pos), "review");
    nameAction(dirToggle(&menu, hit, m_fullDirs, &folder), "dirToggle");
    nameAction(blameMenuAction(&menu, pos, path), "blame");
    nameAction(discardMenuAction(&menu, pos), "discard");
    finishPathMenu(&menu, pos, path, folder);
}
