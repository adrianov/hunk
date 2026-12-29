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

void testEnv()
{
    const DiffRow row = rowOf("env.example", "API_URL=http://api # local");
    CHECK(has(row, SynKind::Type, "API_URL"));
    CHECK(has(row, SynKind::String, "http://api"));
    CHECK(has(row, SynKind::Comment, "# local"));
    CHECK(has(rowOf(".env", "# API"), SynKind::Comment, "# API"));
    CHECK(rowOf(".env", "API_TOKEN=token").rightSyn.size() == 2);
}

void testEnvName()
{
    // Name wins over content: a continued quote would fail envAssign alone.
    CHECK(has(docOf(".env.production", {"FOO=\"one", "two\"", "BAR=2"}).rows.at(2), SynKind::Type, "BAR"));
    // Known extensions keep their language: env.rb is Ruby, not Env.
    CHECK(has(rowOf("config/env.rb", "def load"), SynKind::Keyword, "def"));
}

void testEnvContent()
{
    const FileDiff file =
        docOf("config/secrets.example", {"# keep images", "IMAGE_KEEP_HOURS=48", "ENABLE_API_DOCS=1"});
    CHECK(has(file.rows.at(0), SynKind::Comment, "# keep images"));
    CHECK(has(file.rows.at(1), SynKind::Type, "IMAGE_KEEP_HOURS"));
    CHECK(has(file.rows.at(1), SynKind::String, "48"));
}

void testEnvSkip()
{
    CHECK(docOf("notes.txt", {"# hi", "not an assignment"}).rows.at(0).rightSyn.isEmpty());
    const FileDiff script = docOf("setup", {"#!/bin/sh", "FOO=1"});
    CHECK(!has(script.rows.at(1), SynKind::Type, "FOO"));
    CHECK(has(script.rows.at(0), SynKind::Comment, "#!/bin/sh"));
}

void testEnvExport()
{
    const DiffRow row = rowOf("config/app.env", "export TOKENS='a b'");
    CHECK(has(row, SynKind::Keyword, "export"));
    CHECK(has(row, SynKind::Type, "TOKENS"));
    CHECK(has(row, SynKind::String, "'a b'"));
}

} // namespace

int envTests()
{
    testEnv();
    testEnvName();
    testEnvContent();
    testEnvSkip();
    testEnvExport();
    return g_fails;
}
