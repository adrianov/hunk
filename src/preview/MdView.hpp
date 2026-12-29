// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"
#include "MdRead.hpp"

#include <QWidget>

class DiffCanvas;
class QButtonGroup;
class QLabel;
class QPushButton;
class QSplitter;
class QStackedWidget;
class QWebEngineView;

// Source or rendered view for the markdown file in the diff.
class MdView : public QWidget {
public:
    explicit MdView(DiffCanvas *canvas, QWidget *parent = nullptr);

    void setLabels(const QString &left, const QString &right);
    int shownFile() const { return m_file; }
    void leaveFile(int file);
    void track(int file, const DiffDoc &doc, const QString &root);
    void reload(const DiffDoc &doc, const QString &root);
    void dropShown(int file);
    void showSource();
    void applyTheme();

private:
    void buildBar();
    void wireSwitch();
    void buildPage();
    QWidget *buildPane(QLabel **caption);
    void ensureBrowser(QWebEngineView **view, QWidget *pane);
    void choose(int id);
    void apply();
    void showTitle(const FileDiff &file);
    void setBarFile(const FileDiff &file);
    void setMarkTip(const QString &tip);
    void showDocs(const FileDiff &file);
    const FileDiff *currentFile() const;

    DiffCanvas *m_canvas = nullptr;
    const DiffDoc *m_doc = nullptr;
    QWidget *m_bar = nullptr;
    QWidget *m_page = nullptr;
    QStackedWidget *m_stack = nullptr;
    QSplitter *m_split = nullptr;
    QWidget *m_leftPane = nullptr;
    QWidget *m_rightPane = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_counts = nullptr;
    QLabel *m_leftCaption = nullptr;
    QLabel *m_rightCaption = nullptr;
    QPushButton *m_source = nullptr;
    QPushButton *m_rendered = nullptr;
    QButtonGroup *m_modes = nullptr;
    QWebEngineView *m_left = nullptr;
    QWebEngineView *m_right = nullptr;
    QString m_root;
    QString m_leftName;
    QString m_rightName;
    ReadText m_text;
    int m_file = -1;
    bool m_on = false;
};
