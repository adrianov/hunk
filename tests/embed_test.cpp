// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "Syntax.hpp"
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

FileDiff docOf(const QString &path, const QStringList &lines)
{
    FileDiff file;
    file.newPath = path;
    for (const QString &line : lines) {
        DiffRow row;
        row.rightText = line;
        file.rows.append(row);
    }
    DiffDoc doc;
    doc.files.append(file);
    highlightDoc(&doc);
    return doc.files.at(0);
}

DiffRow rowOf(const QString &path, const QString &line)
{
    return docOf(path, {line}).rows.at(0);
}

bool has(const DiffRow &row, SynKind kind, const QString &expect)
{
    for (const SynSpan &span : row.rightSyn) {
        if (span.kind == kind && row.rightText.mid(span.start, span.end - span.start) == expect)
            return true;
    }
    return false;
}

void testScriptBody()
{
    const FileDiff file = docOf("index.html", {"<script type=\"module\">", "const tank = { w: 34 };"});
    const QList<DiffRow> rows = file.rows;
    CHECK(has(rows.at(0), SynKind::Keyword, "<script"));
    CHECK(has(rows.at(1), SynKind::Keyword, "const"));
    CHECK(has(rows.at(1), SynKind::Variable, "tank"));
    CHECK(has(rows.at(1), SynKind::Number, "34"));
}

void testScriptClose()
{
    const FileDiff file = docOf("index.html", {"<script>", "</script>", "<p>done</p>"});
    const QList<DiffRow> rows = file.rows;
    CHECK(has(rows.at(0), SynKind::Keyword, "<script"));
    CHECK(has(rows.at(1), SynKind::Keyword, "</script>"));
    CHECK(has(rows.at(2), SynKind::Keyword, "<p"));
}

void testStyleBody()
{
    const FileDiff file = docOf("index.html", {"<style>", "body { color: #fff; }", "</style>", "<b>hi</b>"});
    const QList<DiffRow> rows = file.rows;
    CHECK(has(rows.at(0), SynKind::Keyword, "<style"));
    CHECK(has(rows.at(1), SynKind::Variable, "body"));
    CHECK(has(rows.at(1), SynKind::Number, "#fff"));
    CHECK(has(rows.at(2), SynKind::Keyword, "</style>"));
    CHECK(has(rows.at(3), SynKind::Keyword, "<b"));
}

void testScriptNotes()
{
    const FileDiff file = docOf("index.html", {"<script>", "const url = 'https://x'; // note"});
    const DiffRow row = file.rows.at(1);
    CHECK(has(row, SynKind::String, "'https://x'"));
    CHECK(has(row, SynKind::Comment, "// note"));
}

void testScriptCommentResume()
{
    const FileDiff file = docOf("index.html", {"<script>", "/* span", "end */ let a = 1;", "</script>"});
    const QList<DiffRow> rows = file.rows;
    CHECK(has(rows.at(1), SynKind::Comment, "/* span"));
    CHECK(has(rows.at(2), SynKind::Comment, "end */"));
    CHECK(has(rows.at(2), SynKind::Keyword, "let"));
    CHECK(has(rows.at(3), SynKind::Keyword, "</script>"));
}

// Colors one line of an open region, seeding the carried-over inner state by hand.
DiffRow resumed(const QString &text, Scan *scan)
{
    QList<SynSpan> spans;
    resumeEmbed(text, ruleFor(Lang::Html), scan, &spans);
    DiffRow row;
    row.rightText = text;
    row.rightSyn = spans;
    return row;
}

void testScriptInnerStringResume()
{
    // An inner multi-line string carries over inside the region like it does outside it,
    // resuming as a string and then handing back to the embedded language.
    Scan scan;
    scan.embed = Lang::Js;
    scan.triple = true;
    scan.quote = '"';
    const DiffRow open = resumed(QStringLiteral("still text"), &scan);
    CHECK(has(open, SynKind::String, "still text"));
    CHECK(scan.triple);
    const DiffRow close = resumed(QStringLiteral("end \"\"\"; let ok = 1;"), &scan);
    CHECK(has(close, SynKind::String, "end \"\"\""));
    CHECK(has(close, SynKind::Keyword, "let"));
    CHECK(!scan.triple);
}

void testScriptCloseState()
{
    // The region's closing tag kills the carried-over inner state: the scan that survives
    // colors HTML tags again instead of resuming a fence or a string.
    Scan scan;
    scan.embed = Lang::Js;
    scan.triple = true;
    scan.quote = '"';
    const DiffRow end = resumed(QStringLiteral("end \"\"\""), &scan);
    CHECK(has(end, SynKind::String, "end \"\"\""));
    CHECK(!scan.triple);
    const DiffRow done = resumed(QStringLiteral("</script>"), &scan);
    CHECK(has(done, SynKind::Keyword, "</script>"));
    CHECK(scan.embed == Lang::None);
    CHECK(!scan.triple);
    CHECK(scan.quote == 0);
}

void testScriptSameLine()
{
    const DiffRow row = rowOf("index.html", "<script>var a = 1;</script><b>x</b>");
    CHECK(has(row, SynKind::Keyword, "<script"));
    CHECK(has(row, SynKind::Keyword, "var"));
    CHECK(has(row, SynKind::Variable, "a"));
    CHECK(has(row, SynKind::Keyword, "</script>"));
    CHECK(has(row, SynKind::Keyword, "<b"));
}

void testScriptBoundary()
{
    const FileDiff file = docOf("index.html", {"<script>", "load('</scripts>');", "let ok = 1;", "</script>"});
    const QList<DiffRow> rows = file.rows;
    CHECK(has(rows.at(1), SynKind::String, "'</scripts>'"));
    CHECK(has(rows.at(2), SynKind::Keyword, "let"));
    CHECK(has(rows.at(3), SynKind::Keyword, "</script>"));
}

void testScriptPlainTags()
{
    // A src tag has no body and a self-closing tag never opens one.
    const DiffRow src = rowOf("index.html", "<script src=\"a.js\"></script>");
    CHECK(has(src, SynKind::Keyword, "<script"));
    CHECK(has(src, SynKind::Keyword, "</script>"));
    const DiffRow self = rowOf("index.html", "<style/>x");
    CHECK(has(self, SynKind::Keyword, "<style"));
    CHECK(self.rightSyn.last().end <= 8);
}

void testErbScript()
{
    const FileDiff file = docOf("app/views/x.html.erb", {"<script>", "const id = <%= @id %>;", "track(id);",
                                                         "</script>"});
    const QList<DiffRow> rows = file.rows;
    CHECK(has(rows.at(0), SynKind::Keyword, "<script"));
    CHECK(has(rows.at(1), SynKind::Keyword, "const"));
    CHECK(has(rows.at(1), SynKind::Variable, "@id"));
    CHECK(has(rows.at(2), SynKind::Method, "track"));
    CHECK(has(rows.at(3), SynKind::Keyword, "</script>"));
}

void testVueScript()
{
    const FileDiff file = docOf("App.vue", {"<script setup>", "const x = 1;", "</script>"});
    CHECK(has(file.rows.at(1), SynKind::Keyword, "const"));
}

} // namespace

int embedTests()
{
    testScriptBody();
    testScriptClose();
    testStyleBody();
    testScriptNotes();
    testScriptCommentResume();
    testScriptInnerStringResume();
    testScriptCloseState();
    testScriptSameLine();
    testScriptBoundary();
    testScriptPlainTags();
    testErbScript();
    testVueScript();
    return g_fails;
}
