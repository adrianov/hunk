// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QTreeWidget>

// The file list with the folder of the topmost visible file pinned to the top,
// so a long flat list always names the directory being read.
class FileTree : public QTreeWidget {
public:
    explicit FileTree(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int topRowHeight(const QModelIndex &top) const;
};
