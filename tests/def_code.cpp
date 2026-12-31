// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DefColor.hpp"

#include "SyntaxRule.hpp"

#include <QDebug>

namespace {

int g_fails = 0;

void check(bool ok, const char *text, int line)
{
    if (ok)
        return;
    qCritical() << "fail" << text << "at" << line;
    ++g_fails;
}

#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

bool spanAt(const DiffRow &row, SynKind kind, int start, int end)
{
    for (const SynSpan &span : row.rightSyn) {
        if (span.kind == kind && span.start == start && span.end == end)
            return true;
    }
    return false;
}

// A JS definition inside an HTML file colors as JavaScript even though the snippet
// shows no script tag.
void checkHtmlSnippet()
{
    const FileDiff html = colorDefSnippet(QStringLiteral("const causticsTex = canvasTex(512, 512);"),
                                          QStringLiteral("site/index.html"));
    CHECK(html.rows.size() == 1);
    CHECK(spanAt(html.rows.at(0), SynKind::Keyword, 0, 5));
    CHECK(spanAt(html.rows.at(0), SynKind::Method, 20, 29));
}

// Every row of a multi-line body colors, not just the first.
void checkMultiLine()
{
    const FileDiff body = colorDefSnippet(QStringLiteral("function heat(x) {\n  return x + 1;\n}"),
                                          QStringLiteral("site/index.html"));
    CHECK(body.rows.size() == 3);
    CHECK(spanAt(body.rows.at(0), SynKind::Keyword, 0, 8));
    CHECK(spanAt(body.rows.at(1), SynKind::Keyword, 2, 8));
    CHECK(body.rows.at(2).rightSyn.isEmpty()); // a lone } paints plain, like the diff
}

// A plain JavaScript file needs no opener row.
void checkPlainJs()
{
    const FileDiff plain = colorDefSnippet(QStringLiteral("const rate = 4;"), QStringLiteral("site/app.js"));
    CHECK(plain.rows.size() == 1);
    CHECK(spanAt(plain.rows.at(0), SynKind::Keyword, 0, 5));
}

} // namespace

int defCodeTests()
{
    checkHtmlSnippet();
    checkMultiLine();
    checkPlainJs();
    return g_fails;
}
