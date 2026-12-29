// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "MdView.hpp"
#include "ReviewStore.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>

void MainWindow::buildDiffPane()
{
    m_diff = new DiffCanvas(this);
    m_md = new MdView(m_diff, this);
    auto *split = new QSplitter(this);
    split->addWidget(makeFilePane());
    split->addWidget(m_md);
    split->setStretchFactor(0, 0);
    split->setStretchFactor(1, 1);
    split->setSizes({300, 980});
    setCentralWidget(split);
}

namespace {

QPlainTextEdit *makeEditor(QWidget *parent)
{
    auto *editor = new QPlainTextEdit(parent);
    editor->setPlaceholderText(QStringLiteral("Click a line number in the diff, then write a review comment."));
    editor->setEnabled(false);
    return editor;
}

QCheckBox *makeCleanup(QWidget *parent, bool smoke)
{
    auto *box = new QCheckBox(QStringLiteral("Auto cleanup reviews for changed lines"), parent);
    box->setChecked(smoke || QSettings().value(QStringLiteral("autoCleanup"), true).toBool());
    return box;
}

QHBoxLayout *reviewButtons(QWidget *parent, QPushButton *&copy, QPushButton *&clear, QCheckBox *cleanup)
{
    copy = new QPushButton(QStringLiteral("Copy Reviews"), parent);
    setButtonIcon(copy, buttonIcon(ButtonIcon::Copy));
    clear = new QPushButton(QStringLiteral("Clear Reviews"), parent);
    auto *buttons = new QHBoxLayout();
    buttons->addWidget(cleanup);
    buttons->addStretch();
    buttons->addWidget(clear);
    buttons->addWidget(copy);
    return buttons;
}

} // namespace

QWidget *MainWindow::reviewPanel()
{
    m_notes = new QListWidget(this);
    m_notes->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_editor = makeEditor(this);
    m_cleanup = makeCleanup(this, m_smoke);
    auto *panel = new QWidget(this);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(10, 4, 10, 10);
    auto *comments = new QSplitter(panel);
    comments->setChildrenCollapsible(false);
    comments->addWidget(m_notes);
    comments->addWidget(m_editor);
    comments->setSizes({420, 840});
    layout->addWidget(comments, 1);
    layout->addLayout(reviewButtons(this, m_copy, m_clear, m_cleanup));
    return panel;
}

void MainWindow::buildReviews()
{
    m_dock = new QDockWidget(QStringLiteral("Reviews"), this);
    m_dock->setObjectName(QStringLiteral("reviews"));
    m_dock->setWidget(reviewPanel());
    addDockWidget(Qt::BottomDockWidgetArea, m_dock);
    auto *view = menuBar()->addMenu(QStringLiteral("View"));
    view->addAction(m_dock->toggleViewAction());
    view->addSeparator();
    addThemeMenu(view);
    addAbout(view);
}

namespace {

int firstFileIndex(const QTreeWidgetItem *item)
{
    if (!item)
        return -1;
    const int index = item->data(0, Qt::UserRole).toInt();
    if (index >= 0)
        return index;
    for (int child = 0; child < item->childCount(); ++child) {
        const int found = firstFileIndex(item->child(child));
        if (found >= 0)
            return found;
    }
    return -1;
}

} // namespace

void MainWindow::openTreeItem(QTreeWidgetItem *item)
{
    if (const QString path = hitPath(item); !path.isEmpty()) {
        openHit(path);
        return;
    }
    const int index = firstFileIndex(item);
    if (index < 0)
        return;
    markSeenFile(index);
    m_navLock = true;
    m_diff->showFile(index);
    m_navLock = false;
    m_md->track(index, m_doc, m_root);
}

void MainWindow::wireTree()
{
    connect(m_filter, &QLineEdit::textChanged, this, &MainWindow::rebuildTree);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::rebuildTree);
    connect(m_unhide, &QPushButton::clicked, this, &MainWindow::unhideReviewed);
    m_tree->viewport()->installEventFilter(this);
    connect(m_tree, &QTreeWidget::itemClicked, this, &MainWindow::openTreeItem);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, &MainWindow::filePathMenu);
    wireTreePin();
    connect(m_diff, &DiffCanvas::fileScrolled, this, &MainWindow::selectTreeFile);
    connect(m_diff, &DiffCanvas::commentRequested, this, &MainWindow::commentAt);
    connect(m_diff, &DiffCanvas::reviewRequested, this, &MainWindow::hideReviewed);
    connect(m_diff, &DiffCanvas::openDefinition, this, &MainWindow::openDefinition);
    connect(m_diff, &DiffCanvas::revertRequested, this, &MainWindow::revertSelection);
    connect(m_diff, &DiffCanvas::searchRequested, m_search, &QLineEdit::setText);
    connect(m_diff, &DiffCanvas::blameRequested, this, &MainWindow::toggleBlame);
    wireAlign();
}

void MainWindow::wireNotes()
{
    m_notes->viewport()->installEventFilter(this);
    m_notes->installEventFilter(this);
    connect(m_notes->verticalScrollBar(), &QScrollBar::valueChanged, this, &MainWindow::placeNoteRows);
    connect(m_notes, &QListWidget::currentRowChanged, this, &MainWindow::showNote);
    connect(m_editor, &QPlainTextEdit::textChanged, this, &MainWindow::saveNote);
    connect(m_copy, &QPushButton::clicked, this, &MainWindow::copyReviews);
    connect(m_clear, &QPushButton::clicked, m_store, &ReviewStore::clear);
    connect(m_cleanup, &QCheckBox::toggled, this, [this](bool on) {
        if (!m_smoke)
            QSettings().setValue(QStringLiteral("autoCleanup"), on);
        m_store->sync(m_doc, on);
    });
}

void MainWindow::wireMode()
{
    connect(m_mode, &QComboBox::currentIndexChanged, this, &MainWindow::reloadFresh);
    connect(m_base, &QComboBox::activated, this, &MainWindow::reloadIfRangeChanged);
    connect(m_head, &QComboBox::activated, this, &MainWindow::reloadIfRangeChanged);
    if (m_base->lineEdit())
        connect(m_base->lineEdit(), &QLineEdit::editingFinished, this, &MainWindow::reloadIfRangeChanged);
    if (m_head->lineEdit())
        connect(m_head->lineEdit(), &QLineEdit::editingFinished, this, &MainWindow::reloadIfRangeChanged);
}
