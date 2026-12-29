// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include "DiffCanvas.hpp"
#include "DiffColors.hpp"
#include "MdRead.hpp"

#include <QButtonGroup>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QVBoxLayout>

MdView::MdView(DiffCanvas *canvas, QWidget *parent)
    : QWidget(parent)
    , m_canvas(canvas)
{
    buildBar();
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    lay->addWidget(m_bar);
    lay->addWidget(m_canvas, 1);
    m_canvas->viewport()->installEventFilter(this);
    connect(m_canvas, &DiffCanvas::layoutChanged, this, [this] { placeDocs(); });
    connect(m_canvas->verticalScrollBar(), &QScrollBar::valueChanged, this, [this] { placeDocs(); });
    wireSwitch();
    applyTheme();
}

void MdView::leaveFile(int file)
{
    if (m_file != file)
        return;
    m_file = -1;
    apply();
}

const FileDiff *MdView::currentFile() const
{
    if (!m_doc || m_file < 0 || m_file >= m_doc->files.size())
        return nullptr;
    return &m_doc->files.at(m_file);
}

void MdView::choose(int id)
{
    const bool on = id == 1;
    if (on == m_on || !m_doc)
        return;
    m_on = on;
    apply();
}

void MdView::apply()
{
    const FileDiff *file = currentFile();
    const bool md = file && markdownFile(*file);
    m_bar->setVisible(md);
    if (md) {
        setBarFile(*file);
        showTitle(*file);
        setMarkTip(file->markTip());
    }
    m_canvas->barFile(md ? m_file : -1);
    m_canvas->setRendered(m_on);
    if (m_on)
        placeDocs();
    else
        dropDocs();
}

void MdView::showTitle(const FileDiff &file)
{
    m_title->setText(file.title());
    QString tip = file.title();
    if (const QString when = file.lifeTip(); !when.isEmpty())
        tip += QLatin1Char('\n') + when;
    m_title->setToolTip(tip);
    m_counts->setText(QStringLiteral("<span style=\"color:%1\">+%2</span>  <span style=\"color:%3\">−%4</span>")
                          .arg(kAddFg.name(), QString::number(file.adds), kDelFg.name(), QString::number(file.dels)));
}

void MdView::track(int file, const DiffDoc &doc, const QString &root)
{
    m_file = file;
    m_doc = &doc;
    m_root = root;
    apply();
}

void MdView::reload(const DiffDoc &doc, const QString &root)
{
    if (m_file >= doc.files.size())
        m_file = -1;
    dropDocs();
    track(m_file, doc, root);
}

void MdView::dropShown(int file)
{
    if (m_file == file)
        m_file = -1;
    else if (m_file > file)
        --m_file;
}

void MdView::showSource()
{
    if (!m_on)
        return;
    m_on = false;
    m_modes->blockSignals(true);
    m_source->setChecked(true);
    m_modes->blockSignals(false);
    apply();
}

void MdView::applyTheme()
{
    m_bar->update();
    tintWidget(m_title, kFile);
    dropDocs();
    if (m_on)
        placeDocs();
}
