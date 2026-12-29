// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "GitBlame.hpp"

#include <QFrame>

#include <functional>

class QGridLayout;
class QLabel;
class QTextBrowser;

// The author and revision stay in the file-style header while the Markdown message scrolls.
class BlamePopup : public QFrame {
public:
    explicit BlamePopup(QWidget *parent);
    std::function<void()> onEnter;
    std::function<void()> onLeave;
    void present(const BlameLine &line, const QPoint &global);

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int setRevision(const BlameLine &line);
    void fillHeader(const BlameLine &line);
    void place(const QPoint &global, const QRect &area);
    void fitMessage(const QString &message, int space);

    QGridLayout *m_header = nullptr;
    QLabel *m_author = nullptr;
    QLabel *m_mail = nullptr;
    QLabel *m_time = nullptr;
    QLabel *m_commit = nullptr;
    QTextBrowser *m_text = nullptr;
};
