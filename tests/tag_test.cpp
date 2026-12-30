// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "Syntax.hpp"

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

void testTagAttrs()
{
    const DiffRow row = rowOf("index.html", "<div class=\"card\" id=\"main\">");
    CHECK(has(row, SynKind::Keyword, "<div"));
    CHECK(has(row, SynKind::Type, "class"));
    CHECK(has(row, SynKind::String, "\"card\""));
    CHECK(has(row, SynKind::Type, "id"));
    CHECK(has(row, SynKind::String, "\"main\""));
    CHECK(has(row, SynKind::Keyword, ">"));
}

void testTagValues()
{
    CHECK(has(rowOf("index.html", "<meta charset=utf-8>"), SynKind::String, "utf-8"));
    CHECK(has(rowOf("index.html", "<a href='/x'>"), SynKind::String, "'/x'"));
    CHECK(has(rowOf("index.html", "<input disabled>"), SynKind::Type, "disabled"));
    CHECK(has(rowOf("index.html", "<img src=\"x.png\" />"), SynKind::String, "\"x.png\""));
}

void testTagNames()
{
    CHECK(has(rowOf("index.html", "</div>"), SynKind::Keyword, "</div"));
    CHECK(has(rowOf("index.html", "<!doctype html>"), SynKind::Keyword, "<!doctype"));
    CHECK(has(rowOf("Info.plist", "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"), SynKind::Keyword, "<?xml"));
    CHECK(has(rowOf("Info.plist", "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"), SynKind::String, "\"1.0\""));
}

void testTagPlain()
{
    CHECK(rowOf("index.html", "a < b").rightSyn.isEmpty());
    CHECK(!has(rowOf("index.html", "x <3 y"), SynKind::Keyword, "<3"));
}

void testVueAttrs()
{
    const DiffRow row = rowOf("App.vue", "<input @click.stop=\"go()\" :value=\"count\">");
    CHECK(has(row, SynKind::Type, "@click.stop"));
    CHECK(has(row, SynKind::String, "\"go()\""));
    CHECK(has(row, SynKind::Type, ":value"));
    CHECK(has(row, SynKind::String, "\"count\""));
}

void testEntities()
{
    CHECK(has(rowOf("index.html", "fish &amp; chips"), SynKind::Number, "&amp;"));
    CHECK(has(rowOf("index.html", "it&#39;s"), SynKind::Number, "&#39;"));
    CHECK(rowOf("index.html", "fish & chips").rightSyn.isEmpty());
    CHECK(rowOf("index.html", "&unknown tail").rightSyn.isEmpty());
}

void testErbTagAttr()
{
    const DiffRow row = rowOf("app/views/body.html.erb", "<div class=\"card\" <%= flag %>>");
    CHECK(has(row, SynKind::Keyword, "<div"));
    CHECK(has(row, SynKind::Type, "class"));
    CHECK(has(row, SynKind::String, "\"card\""));
}

void testEmbedStillOn()
{
    const FileDiff file = docOf("index.html", {"<script>", "const x = 1;", "</script>"});
    CHECK(has(file.rows.at(0), SynKind::Keyword, "<script"));
    CHECK(has(file.rows.at(1), SynKind::Keyword, "const"));
}

} // namespace

int tagTests()
{
    testTagAttrs();
    testTagValues();
    testTagNames();
    testTagPlain();
    testVueAttrs();
    testEntities();
    testErbTagAttr();
    testEmbedStillOn();
    return g_fails;
}
