// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include "MdHtml.hpp"
#include "MdRead.hpp"

#include <QButtonGroup>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QSplitter>
#include <QVBoxLayout>
#include <QWebEngineView>

void MdView::wireSwitch()
{
    m_modes = new QButtonGroup(this);
    m_modes->setExclusive(true);
    m_modes->addButton(m_source, 0);
    m_modes->addButton(m_rendered, 1);
    connect(m_modes, &QButtonGroup::idClicked, this, [this](int id) { choose(id); });
}

QWidget *MdView::buildPane(QLabel **caption)
{
    auto *pane = new QWidget(m_page);
    auto *lay = new QVBoxLayout(pane);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    *caption = new QLabel(pane);
    (*caption)->setMinimumWidth(0);
    (*caption)->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    (*caption)->setContentsMargins(12, 6, 12, 6);
    lay->addWidget(*caption);
    return pane;
}

void MdView::ensureBrowser(QWebEngineView **view, QWidget *pane)
{
    if (*view)
        return;
    *view = new QWebEngineView(pane);
    prepareMarkdown(*view);
    static_cast<QVBoxLayout *>(pane->layout())->addWidget(*view, 1);
}

void MdView::buildPage()
{
    m_page = new QWidget(this);
    m_leftPane = buildPane(&m_leftCaption);
    m_rightPane = buildPane(&m_rightCaption);
    m_split = new QSplitter(m_page);
    m_split->setChildrenCollapsible(false);
    m_split->addWidget(m_leftPane);
    m_split->addWidget(m_rightPane);
    auto *lay = new QVBoxLayout(m_page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(m_split);
    paintGround(m_page);
}
