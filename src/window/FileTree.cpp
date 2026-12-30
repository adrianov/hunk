// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "FileTree.hpp"

#include "DiffColors.hpp"

#include <QPainter>

namespace {

// The top-level folder row above `at`, when it has scrolled off the top.
QModelIndex folderOf(const QTreeWidget *tree, QModelIndex at)
{
    if (!at.isValid())
        return {};
    while (at.parent().isValid())
        at = at.parent();
    return tree->visualRect(at).y() >= 0 ? QModelIndex() : at;
}

void drawBar(QTreeWidget *tree, const QString &name, int bar)
{
    QPainter paint(tree->viewport());
    const QRect place(0, 0, tree->viewport()->width(), bar);
    paint.fillRect(place, kBg);
    paint.setPen(kMuted);
    paint.drawText(place.adjusted(tree->indentation() + 2, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft, name);
    paint.setPen(kLine);
    paint.drawLine(place.left(), place.bottom(), place.right(), place.bottom());
}

} // namespace

FileTree::FileTree(QWidget *parent)
    : QTreeWidget(parent)
{
}

int FileTree::topRowHeight(const QModelIndex &top) const
{
    return uniformRowHeights() ? rowHeight(top) : visualRect(top).height();
}

// When the folder row of the topmost visible file has scrolled away, draw its
// name over the top of the list, like the stuck file title in the diff pane.
void FileTree::paintEvent(QPaintEvent *event)
{
    QTreeWidget::paintEvent(event);
    const QModelIndex top = folderOf(this, indexAt(QPoint(1, 1)));
    if (!top.isValid())
        return;
    const QString name = top.data(Qt::DisplayRole).toString();
    const int bar = topRowHeight(top);
    if (name.isEmpty() || bar <= 0)
        return;
    drawBar(this, name, bar);
}
