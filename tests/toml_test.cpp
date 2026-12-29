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

DiffRow rowOf(const QString &path, const QString &line)
{
    FileDiff file;
    file.newPath = path;
    DiffRow row;
    row.rightText = line;
    file.rows.append(row);
    DiffDoc doc;
    doc.files.append(file);
    highlightDoc(&doc);
    return doc.files.at(0).rows.at(0);
}

bool has(const DiffRow &row, SynKind kind, const QString &expect)
{
    for (const SynSpan &span : row.rightSyn) {
        if (span.kind == kind && row.rightText.mid(span.start, span.end - span.start) == expect)
            return true;
    }
    return false;
}

void testTomlKey()
{
    const DiffRow row = rowOf("Cargo.toml", "edition = \"2022\"");
    CHECK(has(row, SynKind::Keyword, "edition"));
    CHECK(has(row, SynKind::String, "\"2022\""));
}

void testTomlTable()
{
    CHECK(has(rowOf("Cargo.toml", "[dependencies]"), SynKind::Type, "[dependencies]"));
    CHECK(has(rowOf("Cargo.toml", "[[bin]]"), SynKind::Type, "[[bin]]"));
    CHECK(has(rowOf("Cargo.toml", "[profile.dev]"), SynKind::Type, "[profile.dev]"));
}

void testTomlCommentAndBool()
{
    const DiffRow row = rowOf("Cargo.toml", "lockfile = true # keep");
    CHECK(has(row, SynKind::Keyword, "lockfile"));
    CHECK(has(row, SynKind::Keyword, "true"));
    CHECK(has(row, SynKind::Comment, "# keep"));
    CHECK(has(rowOf("Cargo.toml", "# note"), SynKind::Comment, "# note"));
}

void testTomlLock()
{
    const DiffRow row = rowOf("Cargo.lock", "name = \"serde\"");
    CHECK(has(row, SynKind::Keyword, "name"));
    CHECK(has(row, SynKind::String, "\"serde\""));
    // flake.lock stays plain: it is JSON, not TOML (a KEY=value row would sniff as .env).
    CHECK(rowOf("flake.lock", "\"rev\": \"abc123\"").rightSyn.isEmpty());
}

void testJsonKey()
{
    const DiffRow row = rowOf("server.json", "\"port\": 8080");
    CHECK(has(row, SynKind::Keyword, "\"port\""));
    CHECK(has(row, SynKind::Number, "8080"));
}

void testJsonValue()
{
    const DiffRow row = rowOf("server.json", "\"host\": \"localhost\"");
    CHECK(has(row, SynKind::Keyword, "\"host\""));
    CHECK(has(row, SynKind::String, "\"localhost\""));
    CHECK(has(rowOf("server.json", "\"on\": true"), SynKind::Keyword, "true"));
}

void testManRequest()
{
    const DiffRow row = rowOf("man/rrubocop.1", ".SH NAME");
    CHECK(has(row, SynKind::Keyword, ".SH"));
    CHECK(rowOf("man/rrubocop.1", ".SH NAME").rightSyn.size() == 1);
    CHECK(has(rowOf("man/rrubocop.1", ".TH RUBOCOP 1"), SynKind::Keyword, ".TH"));
    CHECK(has(rowOf("man/rrubocop.1", ".sp"), SynKind::Keyword, ".sp"));
}

void testManCommentAndEscape()
{
    CHECK(has(rowOf("man/rrubocop.1", ".\" note"), SynKind::Comment, ".\" note"));
    const DiffRow row = rowOf("man/rrubocop.1", "rrubocop\\-1.2");
    CHECK(has(row, SynKind::Variable, "\\-"));
}

void testManSectionDigit()
{
    CHECK(has(rowOf("man/setup.8", ".PP"), SynKind::Keyword, ".PP"));
    // Other digit extensions color as man pages too; a word extension does not.
    CHECK(has(rowOf("intro.3", ".br"), SynKind::Keyword, ".br"));
    CHECK(rowOf("notes.10", "hello world").rightSyn.isEmpty());
}

void testPlistTag()
{
    CHECK(has(rowOf("Info.plist", "<key>CFBundleName</key>"), SynKind::Keyword, "<key>"));
    CHECK(has(rowOf("icons/Info.plist.in", "<string>Hunk</string>"), SynKind::Keyword, "<string>"));
    CHECK(has(rowOf("icons/Info.plist.in", "<true/>"), SynKind::Keyword, "<true/>"));
}

void testDesktopEntry()
{
    CHECK(has(rowOf("app.desktop", "[Desktop Entry]"), SynKind::Type, "[Desktop Entry]"));
    const DiffRow row = rowOf("app.desktop", "Name=Hunk");
    CHECK(has(row, SynKind::Keyword, "Name"));
    CHECK(has(row, SynKind::String, "Hunk"));
    CHECK(has(rowOf("app.desktop", "Name[en]=Hunk"), SynKind::Keyword, "Name[en]"));
    CHECK(has(rowOf("app.desktop", "# note"), SynKind::Comment, "# note"));
}

void testDesktopSpace()
{
    const DiffRow row = rowOf("app.desktop", "Name = Hunk");
    CHECK(has(row, SynKind::Keyword, "Name"));
    CHECK(has(row, SynKind::String, "Hunk"));
}

} // namespace

int tomlTests()
{
    testTomlKey();
    testTomlTable();
    testTomlCommentAndBool();
    testTomlLock();
    testJsonKey();
    testJsonValue();
    testManRequest();
    testManCommentAndEscape();
    testManSectionDigit();
    testPlistTag();
    testDesktopEntry();
    testDesktopSpace();
    return g_fails;
}
