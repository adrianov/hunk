// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QWidget>

// Colored, wrapped definition text. Uses the same spans and line breaks as the diff.
class DefCode : public QWidget {
public:
    explicit DefCode(QWidget *parent = nullptr);
    QSize showText(const QString &text, const QString &path, const QFont &font, int barW, int maxH, int minW = 0,
                   int maxW = 624);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct Line {
        QString text;
        QList<Piece> pieces;
        int rows = 1;
    };

    int showLines(const FileDiff &file, const QFont &font, int textW);
    const FileDiff &colorFor(const QString &text, const QString &path);

    // Coloring keyed on the snippet itself: identical text and path reuse the
    // FileDiff instead of re-running the highlighter.
    FileDiff m_file;
    QString m_text;
    QString m_path;
    QFont m_font;
    int m_lineH = 1;
    QList<Line> m_lines;
};
