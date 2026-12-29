// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "GitBlame.hpp"

#include <QFrame>

#include <functional>

class QFrame;
class QLabel;
class QTextBrowser;

// Floating blame card: date and author, email, short hash, then the full commit message as Markdown.
// Type, spacing, and colors follow the app theme and the compact hover markdown scale.
// Grows to the free screen space near the cursor; scrolls only when taller than that.
class BlamePopup : public QFrame {
public:
    explicit BlamePopup(QWidget *parent);
    std::function<void()> onEnter;
    std::function<void()> onLeave;
    void present(const BlameLine &line, const QPoint &global);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void fitMessage(const QString &message, const QPoint &global);

    QLabel *m_head = nullptr;
    QLabel *m_mail = nullptr;
    QLabel *m_commit = nullptr;
    QFrame *m_rule = nullptr;
    QFrame *m_body = nullptr;
    QTextBrowser *m_text = nullptr;
};
