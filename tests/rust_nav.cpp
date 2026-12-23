// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"

#include "RubyDetail.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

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

bool putFile(const QString &root, const char *rel, const char *text)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(text) >= 0;
}

bool putWide(const QString &root)
{
    QByteArray text = "pub struct Wide { pub n: i32 }\nimpl Wide {\n";
    for (int i = 0; i < 41; ++i)
        text += "    fn pad(&self) { let _ = self.n; }\n";
    text += "    fn last(&self) {}\n}\n"
            "pub fn make_wide() { let _ = Wide { n: 1 }; }\n";
    return putFile(root, "src/wide.rs", text.constData());
}

LangSpot spotAt(const QString &root, const char *path, int line, int column, const char *name, const char *receiver = "")
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.column = column;
    spot.name = QLatin1String(name);
    spot.receiver = QLatin1String(receiver);
    return spot;
}

int lineOf(const QStringList &lines, const QString &needle)
{
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).contains(needle))
            return i + 1;
    }
    return 0;
}

bool wordEdge(const QString &text, int at, int end)
{
    const bool left = at == 0 || !(text.at(at - 1).isLetterOrNumber() || text.at(at - 1) == QLatin1Char('_'));
    const bool right = end >= text.size() || !(text.at(end).isLetterOrNumber() || text.at(end) == QLatin1Char('_'));
    return left && right;
}

int colOf(const QString &text, const QString &name)
{
    int found = -1;
    for (int at = text.indexOf(name); at >= 0; at = text.indexOf(name, at + 1)) {
        if (wordEdge(text, at, at + name.size()))
            found = at;
    }
    return found;
}

LangDef hitAt(const QString &root, const char *path, const QStringList &lines, const char *needle, const char *name,
              const char *receiver = "")
{
    const int line = lineOf(lines, QLatin1String(needle));
    const int column = colOf(lines.at(line - 1), QLatin1String(name));
    return lookupDef(spotAt(root, path, line, column, name, receiver));
}

bool seedRepo(const QString &root)
{
    return putFile(root, "src/lib.rs",
                   "mod player;\n"
                   "// Cap for the demuxer cache.\n"
                   "pub const DEMUX_MAX_BYTES: &str = \"512MiB\";\n"
                   "pub fn boot() {\n"
                   "    let _ = DEMUX_MAX_BYTES;\n"
                   "}\n"
                   "const RAW_NOTE: &str = r#\"keep\"#;\n"
                   "pub fn after_raw() {\n"
                   "    let _ = RAW_NOTE;\n"
                   "}\n")
        && putFile(root, "src/player.rs",
                   "pub struct Player { pub volume: i32 }\n"
                   "impl Player {\n"
                   "    pub fn set_option(&self, name: &str, value: &str) {\n"
                   "        let _ = name;\n"
                   "        let _ = value;\n"
                   "    }\n"
                   "    pub fn bump(&mut self) {\n"
                   "        self.volume = 1;\n"
                   "    }\n"
                   "}\n"
                   "pub fn apply(\n"
                   "    unit: &Player,\n"
                   ") {\n"
                   "    unit.set_option(\"demuxer-max-bytes\", crate::DEMUX_MAX_BYTES);\n"
                   "    let n = unit.volume;\n"
                   "    let _ = n;\n"
                   "    n.set_option(\"x\", \"y\");\n"
                   "    let typed: i32 = 1;\n"
                   "    typed.set_option(\"x\", \"y\");\n"
                   "}\n"
                   "pub fn later(cb: fn(i32) -> i32, unit: &Player) {\n"
                   "    let _ = cb;\n"
                   "    unit.set_option(\"later\", \"b\");\n"
                   "}\n"
                   "pub fn one() { let once = 1; let _ = once; }\n"
                   "#[inline(always)]\n"
                   "pub fn ready(unit: &Player) {\n"
                   "    unit.set_option(\"a\", \"b\");\n"
                   "}\n"
                   "pub fn arms(kind: Kind) {\n"
                   "    match kind {\n"
                   "        other => { let _ = other; }\n"
                   "    }\n"
                   "}\n"
                   "pub fn edge() {\n"
                   "    let n = 1;\n"
                   "(n);\n"
                   "}\n")
        && putFile(root, "src/kind.rs",
                   "pub enum Kind { Fast, Slow }\n"
                   "macro_rules! shout {\n"
                   "    () => {};\n"
                   "}\n"
                   "pub fn run() {\n"
                   "    shout!();\n"
                   "    let k = Kind::Fast;\n"
                   "    let _ = k;\n"
                   "}\n")
        && putFile(root, "src/near.rs",
                   "pub fn check(value: i32) -> i32 {\n"
                   "    value\n"
                   "}\n")
        && putFile(root, "lib/far.rs",
                   "pub fn check(value: i32) -> i32 {\n"
                   "    value + 1\n"
                   "}\n")
        && putFile(root, "src/call.rs",
                   "pub fn run() -> i32 {\n"
                   "    check(1)\n"
                   "}\n")
        && putFile(root, "src/hold.rs",
                   "pub struct Hold\n"
                   "{\n"
                   "    n: i32,\n"
                   "}\n"
                   "impl Hold\n"
                   "{\n"
                   "    fn get(&self) -> i32 { self.n }\n"
                   "}\n"
                   "pub fn make() {\n"
                   "    let _ = Hold { n: 1 };\n"
                   "}\n")
        && putWide(root);
}

void testConst(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/lib.rs"));
    const LangDef def = hitAt(root, "src/lib.rs", lines, "let _ = DEMUX_MAX_BYTES", "DEMUX_MAX_BYTES");
    CHECK(def.path == QLatin1String("src/lib.rs"));
    CHECK(def.line == lineOf(lines, QLatin1String("pub const DEMUX_MAX_BYTES")));
    CHECK(def.signature.contains(QLatin1String("512MiB")));
    CHECK(def.comment.contains(QLatin1String("Cap for the demuxer cache")));
}

void testRawConst(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/lib.rs"));
    const LangDef def = hitAt(root, "src/lib.rs", lines, "let _ = RAW_NOTE", "RAW_NOTE");
    CHECK(def.signature.contains(QLatin1String("RAW_NOTE")));
}

void testConstUse(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "crate::DEMUX_MAX_BYTES", "DEMUX_MAX_BYTES", "crate");
    CHECK(def.path == QLatin1String("src/lib.rs"));
    CHECK(def.signature.contains(QLatin1String("DEMUX_MAX_BYTES")));
}

LangSpot constDef(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/lib.rs"));
    const int line = lineOf(lines, QStringLiteral("pub const DEMUX_MAX_BYTES"));
    return spotAt(root, "src/lib.rs", line, colOf(lines.at(line - 1), QStringLiteral("DEMUX_MAX_BYTES")),
                  "DEMUX_MAX_BYTES");
}

void testQuietConst(const QString &root)
{
    CHECK(!lookupDef(constDef(root)).found());
}

void testConstCite(const QString &root)
{
    const LangSpot spot = constDef(root);
    const LangDef use = lookupUse(spot);
    CHECK(use.found());
    CHECK(use.line != spot.line);
    CHECK(use.signature.contains(QLatin1String("DEMUX_MAX_BYTES")));
}

void testFn(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/call.rs"));
    const LangDef def = hitAt(root, "src/call.rs", lines, "check(1)", "check");
    CHECK(def.path == QLatin1String("src/near.rs"));
    CHECK(def.body.contains(QLatin1String("value")));
}

void testType(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "unit: &Player", "Player");
    CHECK(def.path == QLatin1String("src/player.rs"));
    CHECK(def.signature.contains(QLatin1String("struct Player")));
}

void testTypeCite(const QString &root)
{
    const LangDef use = lookupUse(spotAt(root, "src/player.rs", 1, 11, "Player"));
    CHECK(use.signature.contains(QLatin1String("fn set_option")));
}

void testHoldCite(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/hold.rs"));
    CHECK(hitAt(root, "src/hold.rs", lines, "let _ = Hold", "Hold").found());
    const LangDef use = lookupUse(spotAt(root, "src/hold.rs", 1, 11, "Hold"));
    CHECK(use.signature.contains(QLatin1String("fn get")));
}

void testWideCite(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/wide.rs"));
    CHECK(hitAt(root, "src/wide.rs", lines, "Wide { n:", "Wide").found());
    const LangDef use = lookupUse(spotAt(root, "src/wide.rs", 1, 11, "Wide"));
    CHECK(use.signature.contains(QLatin1String("fn last")));
}

void testField(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "unit.volume", "volume", "unit");
    CHECK(def.signature.contains(QLatin1String("volume")));
}

void testMethod(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "unit.set_option", "set_option", "unit");
    CHECK(def.signature.contains(QLatin1String("fn set_option")));
    CHECK(def.owner == QLatin1String("Player"));
}

void testSelf(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "self.volume", "volume", "self");
    CHECK(def.signature.contains(QLatin1String("volume")));
}

void testLocal(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "let _ = n;", "n");
    CHECK(def.line == lineOf(lines, QLatin1String("let n = unit.volume")));
}

void testLocalQuiet(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    CHECK(!hitAt(root, "src/player.rs", lines, "let n = unit.volume", "n").found());
}

void testNearStart(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "(n);", "n");
    CHECK(def.line == lineOf(lines, QLatin1String("let n = 1")));
}

void testParam(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "unit.set_option", "unit");
    CHECK(def.line == lineOf(lines, QLatin1String("unit: &Player")));
}

void testAttrParam(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef param = hitAt(root, "src/player.rs", lines, "unit.set_option(\"a\"", "unit");
    CHECK(param.line == lineOf(lines, QLatin1String("ready(unit")));
    const LangDef method = hitAt(root, "src/player.rs", lines, "unit.set_option(\"a\"", "set_option", "unit");
    CHECK(method.signature.contains(QLatin1String("fn set_option")));
}

void testEnum(const QString &root)
{
    const QStringList kindLines = linesFor(root, QStringLiteral("src/kind.rs"));
    const LangDef kind = hitAt(root, "src/kind.rs", kindLines, "Kind::Fast", "Kind");
    CHECK(kind.signature.contains(QLatin1String("enum Kind")));
    const QStringList lines = linesFor(root, QStringLiteral("src/kind.rs"));
    const LangDef value = hitAt(root, "src/kind.rs", lines, "Kind::Fast", "Fast", "Kind");
    CHECK(value.owner == QLatin1String("Kind"));
}

void testMacro(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/kind.rs"));
    const LangDef def = hitAt(root, "src/kind.rs", lines, "shout!()", "shout");
    CHECK(def.signature.contains(QLatin1String("macro_rules! shout")));
}

void testQuietMod(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/lib.rs"));
    const LangDef def = hitAt(root, "src/lib.rs", lines, "mod player", "player");
    CHECK(def.path == QLatin1String("src/player.rs"));
    CHECK(def.line == 1);
}

void testOnce(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "let _ = once", "once");
    CHECK(def.signature.contains(QLatin1String("let once")));
}

void testMatch(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "let _ = other", "other");
    CHECK(def.line == lineOf(lines, QLatin1String("other =>")));
}

void testMod(const QString &root)
{
    const LangDef opened = lookupDef(spotAt(root, "src/call.rs", 1, 0, "player"));
    CHECK(opened.path == QLatin1String("src/player.rs"));
    CHECK(opened.line == 1);
}

void testMiss(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef def = hitAt(root, "src/player.rs", lines, "n.set_option", "set_option", "n");
    CHECK(!def.found());
    const LangDef typed = hitAt(root, "src/player.rs", lines, "typed.set_option", "set_option", "typed");
    CHECK(!typed.found());
}

void testArrowParam(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/player.rs"));
    const LangDef param = hitAt(root, "src/player.rs", lines, "unit.set_option(\"later\"", "unit");
    CHECK(param.line == lineOf(lines, QLatin1String("later(cb")));
    const LangDef method = hitAt(root, "src/player.rs", lines, "unit.set_option(\"later\"", "set_option", "unit");
    CHECK(method.signature.contains(QLatin1String("fn set_option")));
}

void runConsts(const QString &root)
{
    testConst(root);
    testRawConst(root);
    testConstUse(root);
    testQuietConst(root);
    testConstCite(root);
    testFn(root);
    testType(root);
    testTypeCite(root);
    testHoldCite(root);
    testWideCite(root);
}

void runRustNames(const QString &root)
{
    testField(root);
    testMethod(root);
    testSelf(root);
    testLocal(root);
    testLocalQuiet(root);
    testNearStart(root);
    testParam(root);
    testAttrParam(root);
}

void runRustRest(const QString &root)
{
    testEnum(root);
    testMacro(root);
    testQuietMod(root);
    testMod(root);
    testOnce(root);
    testMatch(root);
    testMiss(root);
    testArrowParam(root);
}

} // namespace

int rustNavTests()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    CHECK(dir.isValid());
    CHECK(seedRepo(root));
    warmLang(root);
    runConsts(root);
    runRustNames(root);
    runRustRest(root);
    return g_fails;
}
