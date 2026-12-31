// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DefColor.hpp"

#include "Syntax.hpp"
#include "SyntaxRule.hpp"

FileDiff colorDefSnippet(const QString &text, const QString &path)
{
    FileDiff file;
    file.newPath = path;
    // A definition inside an HTML file lives in a <script> region, and the snippet
    // carries no tags, so the scanner never opens the embed by itself. Open it
    // synthetically, color, then drop the helper row. (<style> hosts CSS, which no
    // extractor pops definitions for today.)
    const bool html = langFor(path) == Lang::Html;
    if (html) {
        DiffRow open;
        open.rightText = QStringLiteral("<script>");
        file.rows.append(open);
    }
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        DiffRow row;
        row.rightText = line;
        file.rows.append(row);
    }
    DiffDoc doc;
    doc.files.append(file);
    highlightDoc(&doc);
    if (html)
        doc.files[0].rows.removeFirst();
    return doc.files.at(0);
}
