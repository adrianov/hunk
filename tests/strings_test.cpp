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

void testQuoted()
{
    const DiffRow row = rowOf("de.lproj/Localizable.strings", "\"Menu\" = \"Menü\";");
    CHECK(has(row, SynKind::String, "\"Menu\""));
    CHECK(has(row, SynKind::String, "\"Menü\""));
    CHECK(row.rightSyn.size() == 2); // the = and ; stay plain
}

void testComments()
{
    CHECK(has(rowOf("Localizable.strings", "/* view title */"), SynKind::Comment, "/* view title */"));
    CHECK(has(rowOf("Localizable.strings", "// TODO rename"), SynKind::Comment, "// TODO rename"));
    // An unquoted old-style-plist key colors nothing.
    const DiffRow bare = rowOf("Localizable.strings", "key = value;");
    CHECK(!has(bare, SynKind::String, "key"));
    CHECK(!has(bare, SynKind::Keyword, "key"));
}

} // namespace

int stringsTests()
{
    testQuoted();
    testComments();
    return g_fails;
}
