// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "MdHtml.hpp"

#include <QString>
#include <QWebEngineView>

// Live rendered page so the reader can select and copy text.
class MdView : public QWebEngineView {
public:
    explicit MdView(QWidget *parent = nullptr);

    void showSide(const QString &key, const MdSide &side, const QString &dir, bool dark);
    void scrollPage(int y);

    QString key;

private:
    void flushScroll();

    int m_pending = 0;
    bool m_scrollInFlight = false;
    bool m_loaded = false;
};
