// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"
#include "MdRead.hpp"

#include <QHash>
#include <QWidget>

class DiffCanvas;
class QButtonGroup;
class QLabel;
class QPushButton;
class QWebEngineView;

// Source or rendered view for the markdown file in the diff.
class MdView : public QWidget {
public:
    explicit MdView(DiffCanvas *canvas, QWidget *parent = nullptr);

    int shownFile() const { return m_file; }
    void leaveFile(int file);
    void track(int file, const DiffDoc &doc, const QString &root);
    void reload(const DiffDoc &doc, const QString &root);
    void dropShown(int file);
    void showSource();
    void applyTheme();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildBar();
    void wireSwitch();
    void choose(int id);
    void apply();
    void showTitle(const FileDiff &file);
    void setBarFile(const FileDiff &file);
    void setMarkTip(const QString &tip);
    void placeDocs();
    void placeSide(int file, bool left, const QRect &view);
    void dropDocs();
    void fillDoc(QWebEngineView *view, int file, bool left);
    QWebEngineView *docView(int file, bool left);
    void takeDocHigh(int file);
    void fitDoc(QWebEngineView *view, const QRect &pane);
    const FileDiff *currentFile() const;

    DiffCanvas *m_canvas = nullptr;
    const DiffDoc *m_doc = nullptr;
    QWidget *m_bar = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_counts = nullptr;
    QPushButton *m_source = nullptr;
    QPushButton *m_rendered = nullptr;
    QButtonGroup *m_modes = nullptr;
    QHash<int, QWebEngineView *> m_leftDocs;
    QHash<int, QWebEngineView *> m_rightDocs;
    QString m_root;
    int m_file = -1;
    bool m_on = false;
    bool m_placing = false;
};
