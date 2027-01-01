// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCassette.hpp"
#include "DiffPartial.hpp"
#include "Syntax.hpp"

#include <QCoreApplication>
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

bool hasText(const QList<SynSpan> &spans, SynKind kind, const QString &line, const QString &expect)
{
    for (const SynSpan &span : spans) {
        if (span.kind == kind && line.mid(span.start, span.end - span.start) == expect)
            return true;
    }
    return false;
}

DiffDoc colorFile(const QString &path, const QStringList &lines)
{
    FileDiff file;
    file.newPath = path;
    for (const QString &line : lines) {
        DiffRow row;
        row.rightText = line;
        row.leftText = line;
        file.rows.append(row);
    }
    DiffDoc doc;
    doc.files.append(file);
    highlightDoc(&doc);
    return doc;
}

DiffRow firstRow(const QString &path, const QString &line)
{
    return colorFile(path, {line}).files.at(0).rows.at(0);
}

bool rightHas(const DiffRow &row, SynKind kind, const QString &expect)
{
    return hasText(row.rightSyn, kind, row.rightText, expect);
}

void testRubyDef()
{
    const DiffRow row = firstRow("lib/app.rb", "def greet(name) # hi");
    CHECK(rightHas(row, SynKind::Keyword, "def"));
    CHECK(rightHas(row, SynKind::Method, "greet"));
    CHECK(rightHas(row, SynKind::Variable, "name"));
    CHECK(rightHas(row, SynKind::Comment, "# hi"));
}

void testBareDef()
{
    CHECK(rightHas(firstRow("lib/app.rb", "def wave"), SynKind::Method, "wave"));
    CHECK(rightHas(firstRow("lib/app.rb", "mydef wave"), SynKind::Variable, "wave"));
}

void testScopeType()
{
    const DiffRow row = firstRow("src/app.cpp", "Foo::Bar");
    CHECK(rightHas(row, SynKind::Type, "Foo"));
    CHECK(rightHas(row, SynKind::Type, "Bar"));
    CHECK(rightHas(firstRow("src/app.cpp", "int x;"), SynKind::Variable, "x"));
}

void testRubyCall()
{
    const DiffRow row = firstRow("lib/app.rb", "amount = rate.zero?");
    CHECK(rightHas(row, SynKind::Variable, "amount"));
    CHECK(rightHas(row, SynKind::Variable, "rate"));
    CHECK(rightHas(row, SynKind::Method, "zero?"));
}

void testRubyValue()
{
    const DiffRow row = firstRow("lib/app.rb", "  @name = \"Ada\"");
    CHECK(rightHas(row, SynKind::Variable, "@name"));
    CHECK(rightHas(row, SynKind::String, "\"Ada\""));
}

void testRubyInterp()
{
    const DiffRow row = firstRow("lib/app.rb", "SQL = \"a >= #{MIN_STOCK}\"");
    CHECK(rightHas(row, SynKind::String, "\"a >= #{"));
    CHECK(rightHas(row, SynKind::Type, "MIN_STOCK"));
    CHECK(rightHas(row, SynKind::String, "}\""));
}

QList<DiffRow> hereRows(const QStringList &lines)
{
    return colorFile("lib/app.rb", lines).files.at(0).rows;
}

void testHereEnd(const QList<DiffRow> &rows)
{
    CHECK(rightHas(rows.at(1), SynKind::String, "}"));
    CHECK(rightHas(rows.at(2), SynKind::String, "  TEXT"));
    CHECK(rightHas(rows.at(3), SynKind::Type, "NEXT"));
}

void testHerePlain()
{
    const QList<DiffRow> rows = hereRows({"NOTE = <<~'TEXT'", "  Ask later. #{History::ASK_HINT}", "  TEXT"});
    CHECK(!rightHas(rows.at(1), SynKind::Type, ":ASK_HINT"));
    CHECK(rightHas(rows.at(1), SynKind::String, "  Ask later. #{History::ASK_HINT}"));
}

void testHereShift()
{
    CHECK(rightHas(hereRows({"n = total << bits", "NEXT = 1"}).at(1), SynKind::Type, "NEXT"));
}

void testHereOpen()
{
    const QList<DiffRow> rows =
        hereRows({"NOTE = <<~TEXT", "  foo #{", "    History::ASK_HINT", "  } bar", "  TEXT", "NEXT = 1"});
    CHECK(rightHas(rows.at(2), SynKind::Type, "History"));
    CHECK(rightHas(rows.at(2), SynKind::Type, ":ASK_HINT"));
    CHECK(rightHas(rows.at(3), SynKind::String, "} bar"));
    CHECK(rightHas(rows.at(5), SynKind::Type, "NEXT"));
}

void testHereBody(const QList<DiffRow> &rows)
{
    CHECK(rightHas(rows.at(0), SynKind::String, "<<~TEXT"));
    CHECK(rightHas(rows.at(1), SynKind::String, "  Ask later. #{"));
    CHECK(rightHas(rows.at(1), SynKind::Type, "History"));
    CHECK(rightHas(rows.at(1), SynKind::Type, ":ASK_HINT"));
}

void testRubyHere()
{
    const QList<DiffRow> rows =
        hereRows({"NOTE = <<~TEXT.strip", "  Ask later. #{History::ASK_HINT}", "  TEXT", "NEXT = 1"});
    testHereBody(rows);
    testHereEnd(rows);
    testHerePlain();
    testHereShift();
    testHereOpen();
}

void testRubyRegexCode()
{
    const DiffRow row = firstRow("lib/app.rb", "FORMAT_REGEX = /\\A#{MASK_PATTERN}\\z/o");
    CHECK(rightHas(row, SynKind::String, "/\\A#{"));
    CHECK(rightHas(row, SynKind::Type, "MASK_PATTERN"));
    CHECK(rightHas(row, SynKind::String, "}\\z/o"));
    const DiffRow call = firstRow("lib/app.rb", "re = /pre#{user.name}post/");
    CHECK(rightHas(call, SynKind::Variable, "user"));
    CHECK(rightHas(call, SynKind::Method, "name"));
    CHECK(rightHas(call, SynKind::String, "}post/"));
}

void testRubyRegexSlash()
{
    const DiffRow quoted = firstRow("lib/app.rb", "re = /#{ \"a/b\" }/");
    CHECK(rightHas(quoted, SynKind::String, "\"a/b\""));
    CHECK(rightHas(quoted, SynKind::String, "}/"));
    const DiffRow klass = firstRow("lib/app.rb", "re = /[#{NAME}/]/");
    CHECK(rightHas(klass, SynKind::Type, "NAME"));
    CHECK(rightHas(klass, SynKind::String, "}/]/"));
}

void testRubyRegexPlain()
{
    const DiffRow row = firstRow("lib/app.rb", "re = /\\#{MASK}/");
    CHECK(rightHas(row, SynKind::String, "/\\#{MASK}/"));
    CHECK(!rightHas(row, SynKind::Type, "MASK"));
    CHECK(!rightHas(firstRow("lib/app.rb", "re = /foo#{BAR}"), SynKind::Type, "BAR"));
    CHECK(rightHas(firstRow("app.js", "const re = /a#{b}/;"), SynKind::String, "/a#{b}/"));
}

void testRubyRegex()
{
    const DiffRow row = firstRow("spec/a_spec.rb", "expect(io.scan(/id=\"([^\"]+)\"/).flatten).to eq(ids / 2 + rest / 3)");
    CHECK(rightHas(row, SynKind::String, "/id=\"([^\"]+)\"/"));
    CHECK(rightHas(row, SynKind::Variable, "rest"));
    CHECK(rightHas(firstRow("app.tsx", "<Foo /> x /= 2; <p>a</p>"), SynKind::Variable, "a"));
    testRubyRegexCode();
    testRubyRegexSlash();
    testRubyRegexPlain();
}

void testBlock()
{
    const QList<DiffRow> rows = colorFile("src/app.cpp", {"/* start", " still", " end */ int x;"}).files.at(0).rows;
    CHECK(rightHas(rows.at(1), SynKind::Comment, " still"));
    CHECK(rightHas(rows.at(2), SynKind::Keyword, "int"));
}

void testCmakeSet()
{
    const DiffRow row = firstRow("CMakeLists.txt", "set(CMAKE_CXX_STANDARD 20) # c++");
    CHECK(rightHas(row, SynKind::Keyword, "set"));
    CHECK(rightHas(row, SynKind::Number, "20"));
    CHECK(rightHas(row, SynKind::Comment, "# c++"));
}

void testCmakeVar()
{
    const DiffRow row = firstRow("src/CMakeLists.txt", "target_include_directories(core PUBLIC ${CMAKE_SOURCE_DIR}/src)");
    CHECK(rightHas(row, SynKind::Keyword, "target_include_directories"));
    CHECK(rightHas(row, SynKind::Keyword, "PUBLIC"));
    CHECK(rightHas(row, SynKind::Variable, "${CMAKE_SOURCE_DIR}"));
    CHECK(rightHas(firstRow("CMakeLists.txt", "set(FOO \"a ${BAR}\")"), SynKind::String, "\"a ${BAR}\""));
}

void testCmakeName()
{
    CHECK(rightHas(firstRow("mods/extra.cmake", "if(NOT APPLE)"), SynKind::Keyword, "if"));
    CHECK(rightHas(firstRow("mods/extra.cmake", "SET(FOO ON)"), SynKind::Keyword, "ON"));
    CHECK(rightHas(firstRow("CMakeLists.txt", "set(FOO $ENV{PATH})"), SynKind::Variable, "$ENV{PATH}"));
    CHECK(firstRow("notes.txt", "set(FOO 1)").rightSyn.isEmpty());
}

void testGherkinStep()
{
    const DiffRow row = firstRow("features/diff.feature", "  Given a diff of \"README.md\"");
    CHECK(rightHas(row, SynKind::Keyword, "Given"));
    CHECK(rightHas(row, SynKind::String, "\"README.md\""));
    CHECK(!rightHas(row, SynKind::Keyword, "diff"));
}

void testGherkinHead()
{
    CHECK(rightHas(firstRow("features/diff.feature", "Feature: Diff view"), SynKind::Keyword, "Feature"));
    CHECK(rightHas(firstRow("features/diff.feature", "  And the window title"), SynKind::Keyword, "And"));
    CHECK(rightHas(firstRow("features/diff.feature", "# a note"), SynKind::Comment, "# a note"));
    CHECK(rightHas(firstRow("features/diff.feature", "  @wip"), SynKind::Variable, "@wip"));
    CHECK(firstRow("notes.txt", "Given a diff").rightSyn.isEmpty());
}

void testJbuilder()
{
    const DiffRow row = firstRow("app/views/items/show.json.jbuilder", "json.partial! 'shared/item'");
    CHECK(rightHas(row, SynKind::Variable, "json"));
    CHECK(rightHas(row, SynKind::Method, "partial!"));
    CHECK(rightHas(row, SynKind::String, "'shared/item'"));
    CHECK(rightHas(firstRow("app/views/items/show.jbuilder", "json.id @item.id"), SynKind::Variable, "@item"));
}

void testPartial()
{
    const QString line = QStringLiteral("json.partial! 'shared/item'");
    CHECK(railsPartials(QStringLiteral("app/views/items/show.json.jbuilder"), line, 18, QStringLiteral("shared/item"))
          == QStringList{QStringLiteral("/app/views/shared/_item.json.jbuilder")});
    CHECK(railsPartials(QStringLiteral("app/views/items/show.jbuilder"), line, 18, QStringLiteral("shared/item"))
          == QStringList{QStringLiteral("/app/views/shared/_item.jbuilder")});
}

void testYamlCassette()
{
    const DiffRow row = firstRow("spec/cassettes/payments/success.yml", "  method: get # vcr");
    CHECK(rightHas(row, SynKind::Variable, "method"));
    CHECK(rightHas(row, SynKind::Variable, "get"));
    CHECK(rightHas(row, SynKind::Comment, "# vcr"));
    CHECK(rightHas(firstRow("spec/cassettes/payments/success.yml", "      string: ''"), SynKind::String, "''"));
}

void testCassette()
{
    CHECK(vcrCassettes(QStringLiteral("spec/pay_spec.rb"), QStringLiteral("VCR.use_cassette 'payments/success'"), 20,
                       QStringLiteral("payments/success"))
              .contains(QStringLiteral("/spec/cassettes/payments/success.yml")));
}

void testCassetteLocal()
{
    CHECK(vcrCassettes(QStringLiteral("spec/pay_spec.rb"), QStringLiteral("VCR.use_cassette 'paid'"), 18, {})
              .contains(QStringLiteral("/spec/cassettes/paid.yml")));
    CHECK(vcrCassettes(QStringLiteral("notes.md"), QStringLiteral("VCR.use_cassette 'paid'"), 18, {}).isEmpty());
}

void testPartialLocal()
{
    CHECK(railsPartials(QStringLiteral("app/views/items/show.json.jbuilder"), QStringLiteral("json.partial! 'item'"), 17,
                        {})
          == QStringList{QStringLiteral("_item.json.jbuilder")});
    CHECK(railsPartials(QStringLiteral("lib/app.rb"), QStringLiteral("json.partial! 'shared/item'"), 18,
                        QStringLiteral("shared/item"))
              .isEmpty());
}

void testPartialAdmin()
{
    const QString line = QStringLiteral("render partial: 'admin/users/form'");
    CHECK(railsPartials(QStringLiteral("app/admin/users.rb"), line, 18, QStringLiteral("admin/users/form"))
              .contains(QStringLiteral("/app/views/admin/users/_form.arb")));
    CHECK(railsPartials(QStringLiteral("app/views/admin/users/_form.arb"), line, 18, QStringLiteral("admin/users/form"))
              .contains(QStringLiteral("/app/views/admin/users/_form.arb")));
}

void testPlain()
{
    CHECK(firstRow("notes.md", "def not code").rightSyn.isEmpty());
    testJbuilder();
    testPartial();
    testPartialLocal();
    testPartialAdmin();
    testYamlCassette();
    testCassette();
    testCassetteLocal();
    testCmakeSet();
    testCmakeVar();
    testCmakeName();
    testGherkinStep();
    testGherkinHead();
}

DiffRow shellRow(const QString &path, const QString &head, const QString &line)
{
    return colorFile(path, {head, line}).files.at(0).rows.at(1);
}

void testShellShebang()
{
    const DiffRow row = shellRow("bin/deploy", "#!/bin/bash", "if [ -n $NUM_LINES ]; then");
    CHECK(rightHas(row, SynKind::Keyword, "if"));
    CHECK(rightHas(row, SynKind::Variable, "$NUM_LINES"));
}

void testShellNote()
{
    CHECK(rightHas(shellRow("bin/restart", "#!/bin/bash", "# note"), SynKind::Comment, "# note"));
    CHECK(rightHas(firstRow("bin/setup.sh", "if true; then"), SynKind::Keyword, "if"));
}

void testShellSkip()
{
    CHECK(shellRow("bin/rails", "#!/usr/bin/env ruby", "if true").rightSyn.isEmpty());
    CHECK(rightHas(shellRow("bin/logs", "#!/usr/bin/env bash", "echo hi"), SynKind::Keyword, "echo"));
}

void testApos()
{
    const DiffRow row = firstRow("lib/app.rb", "name = don't");
    CHECK(rightHas(row, SynKind::Variable, "name"));
    CHECK(!rightHas(row, SynKind::String, "'t"));
}

void testLongLine()
{
    const QString line = QStringLiteral("var x = 1;") + QString(8000, QLatin1Char('a'));
    const DiffRow row = firstRow("app.js", line);
    CHECK(!row.rightSyn.isEmpty());
    CHECK(row.rightSyn.last().end <= 4000);
}

void testScriptSuffix()
{
    CHECK(rightHas(firstRow("Dockerfile.development", "# note"), SynKind::Comment, "# note"));
    CHECK(rightHas(firstRow("Makefile.ci", "lint:"), SynKind::Variable, "lint"));
}

void testScm()
{
    CHECK(rightHas(firstRow("queries/highlights.scm", "; Function calls"), SynKind::Comment, "; Function calls"));
    const DiffRow row = firstRow("queries/highlights.scm", "(identifier) @function.method");
    CHECK(rightHas(row, SynKind::Variable, "identifier"));
    CHECK(rightHas(row, SynKind::Type, "@function.method"));
    const DiffRow pred = firstRow("queries/highlights.scm", "(#is-not? local)");
    CHECK(rightHas(pred, SynKind::Keyword, "#is-not?"));
    CHECK(rightHas(pred, SynKind::Variable, "local"));
    CHECK(rightHas(firstRow("queries/highlights.scm", "  \"alias\""), SynKind::String, "\"alias\""));
}

void testAlloy()
{
    CHECK(rightHas(firstRow("config.alloy", "// note"), SynKind::Comment, "// note"));
    const DiffRow row = firstRow("config.alloy", "endpoint = \"0.0.0.0:4318\"");
    CHECK(rightHas(row, SynKind::Variable, "endpoint"));
    CHECK(rightHas(row, SynKind::String, "\"0.0.0.0:4318\""));
    CHECK(rightHas(firstRow("config.alloy", "enabled = true"), SynKind::Keyword, "true"));
}

void testCssSass()
{
    const DiffRow row = firstRow("app.sass", "  width: 100% !important");
    CHECK(rightHas(row, SynKind::Variable, "width"));
    CHECK(rightHas(row, SynKind::Number, "100"));
    CHECK(rightHas(row, SynKind::Keyword, "important"));
    CHECK(rightHas(firstRow("app.sass", "// note"), SynKind::Comment, "// note"));
    CHECK(rightHas(firstRow("app.scss", "// note"), SynKind::Comment, "// note"));
    CHECK(rightHas(firstRow("app.css", "color: #fff"), SynKind::Number, "#fff"));
}

void testRename()
{
    FileDiff file;
    file.oldPath = QStringLiteral("app.rb");
    file.newPath = QStringLiteral("app.cpp");
    DiffRow row;
    row.leftText = QStringLiteral("def greet");
    row.rightText = QStringLiteral("int greet;");
    file.rows.append(row);
    DiffDoc doc;
    doc.files.append(file);
    highlightDoc(&doc);
    const DiffRow colored = doc.files.at(0).rows.at(0);
    CHECK(hasText(colored.leftSyn, SynKind::Keyword, colored.leftText, QStringLiteral("def")));
    CHECK(hasText(colored.rightSyn, SynKind::Keyword, colored.rightText, QStringLiteral("int")));
}

} // namespace

int mdTests();
int manTests();
int emphTests();
int envTests();
int erbTests();
int embedTests();
int tagTests();
int tomlTests();
int pbxTests();
int stringsTests();

// The single-row checks that need no suite file.
void miscSuites()
{
    testApos();
    testRename();
    testLongLine();
}

// The plain single-line formats that share no suite file.
void plainSuites()
{
    testScriptSuffix();
    testAlloy();
    testScm();
}

// Every suite in its documented order; each returns its own failure count.
void runSuites()
{
    g_fails += mdTests();
    g_fails += manTests();
    g_fails += emphTests();
    miscSuites();
    g_fails += envTests();
    plainSuites();
    g_fails += erbTests();
    g_fails += embedTests();
    g_fails += tagTests();
    g_fails += tomlTests();
    g_fails += pbxTests();
    g_fails += stringsTests();
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    testRubyDef();
    testBareDef();
    testScopeType();
    testRubyCall();
    testRubyValue();
    testRubyInterp();
    testRubyHere();
    testRubyRegex();
    testBlock();
    testPlain();
    testShellShebang();
    testShellNote();
    testShellSkip();
    testCssSass();
    runSuites();
    Q_UNUSED(app);
    return g_fails == 0 ? 0 : 1;
}
