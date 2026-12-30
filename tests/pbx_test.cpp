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

void testPbxIds()
{
    const DiffRow row = rowOf("AIImageStudio.xcodeproj/project.pbxproj",
        "\tB10000000000000000000001 /* App.swift in Sources */ = {isa = PBXBuildFile; fileRef = B20000000000000000000001 /* App.swift */; };");
    CHECK(has(row, SynKind::Number, "B10000000000000000000001"));
    CHECK(has(row, SynKind::Number, "B20000000000000000000001"));
    CHECK(has(row, SynKind::Comment, "/* App.swift in Sources */"));
    CHECK(has(row, SynKind::Keyword, "isa"));
    CHECK(has(row, SynKind::Keyword, "PBXBuildFile"));
    CHECK(has(row, SynKind::Keyword, "fileRef"));
}

void testPbxKeys()
{
    const DiffRow row = rowOf("project.pbxproj", "\t\tarchiveVersion = 1;");
    CHECK(has(row, SynKind::Keyword, "archiveVersion"));
    CHECK(has(row, SynKind::Number, "1"));
    CHECK(has(rowOf("project.pbxproj", "\tobjects = {"), SynKind::Keyword, "objects"));
}

void testPbxValues()
{
    const DiffRow build = rowOf("project.pbxproj", "\t\t\tPRODUCT_BUNDLE_IDENTIFIER = \"com.example.app\";");
    CHECK(has(build, SynKind::Keyword, "PRODUCT_BUNDLE_IDENTIFIER"));
    CHECK(has(build, SynKind::String, "\"com.example.app\""));
    // A bare value that is neither an id nor a key stays plain.
    const DiffRow bare = rowOf("project.pbxproj", "\tbuildImplicitDependencies = YES;");
    CHECK(!has(bare, SynKind::Variable, "YES"));
    CHECK(!has(bare, SynKind::Keyword, "YES"));
}

void testPbxComments()
{
    CHECK(has(rowOf("project.pbxproj", "// !$*UTF8*$!"), SynKind::Comment, "// !$*UTF8*$!"));
    CHECK(has(rowOf("project.pbxproj", "/* Begin PBXBuildFile section */"), SynKind::Comment, "/* Begin PBXBuildFile section */"));
}

void testPbxNeighbors()
{
    CHECK(has(rowOf("AIImageStudio.xcodeproj/xcshareddata/xcschemes/ais.xcscheme", "<BuildAction"), SynKind::Keyword, "<BuildAction"));
    CHECK(has(rowOf("project.xcworkspace/contents.xcworkspacedata", "<FileRef"), SynKind::Keyword, "<FileRef"));
    const DiffRow pkg = rowOf("project.xcworkspace/xcshareddata/swiftpm/Package.resolved", "\"identity\" : \"cocoaimagehashing\"");
    CHECK(has(pkg, SynKind::Keyword, "\"identity\""));
    CHECK(has(pkg, SynKind::String, "\"cocoaimagehashing\""));
}

} // namespace

int pbxTests()
{
    testPbxIds();
    testPbxKeys();
    testPbxValues();
    testPbxComments();
    testPbxNeighbors();
    return g_fails;
}
