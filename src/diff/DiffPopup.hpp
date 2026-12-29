// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QFrame>

#include <functional>

class QLabel;
class QScrollArea;
class DefPane;

// Floating definition: file and line, then the comment, signature, and body.
// The comment is Markdown with the comment marks and extra blank lines removed.
// Grows to the free screen space near the cursor; scrolls only when taller than that.
// The code uses the diff colors, and long lines wrap the same way.
// A definition in the hovered file is labeled Same file.
// One that exists only in the previous revision is labeled (previous).
class DefPopup : public QFrame {
public:
    explicit DefPopup(QWidget *parent);
    std::function<void()> onEnter;
    std::function<void()> onLeave;
    void present(const LangDef &def, const QFont &font, const QPoint &global, const QString &from);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void fitPane(const QFont &font, const LangDef &def, const QPoint &global);
    void place(const QPoint &global);

    QLabel *m_path = nullptr;
    QScrollArea *m_scroll = nullptr;
    DefPane *m_pane = nullptr;
};
