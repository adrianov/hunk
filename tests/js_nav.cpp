// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "JsNav.hpp"
#include "LangDef.hpp"

#include "LangTune.hpp"
#include "RubyDetail.hpp"
#include "SyntaxRule.hpp"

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

// The use a def at `needle` opens.
LangDef useAt(const QString &root, const char *path, const QStringList &lines, const char *needle, const char *name)
{
    const int defLine = lineOf(lines, QLatin1String(needle));
    const int column = colOf(lines.at(defLine - 1), QLatin1String(name));
    return lookupUse(spotAt(root, path, defLine, column, name));
}

bool seedRepo(const QString &root)
{
    return putFile(root, "site/fish.html",
                   "<!doctype html>\n"
                   "<html>\n"
                   "<body>\n"
                   "<p>const fake = 1</p>\n"
                   "<scripts>const fake2 = 2</scripts>\n"
                   "<script>var inline = 3</script>\n"
                   "<script>document.write(inline)</script>\n"
                   "<script type=\"importmap\">\n"
                   "{ \"imports\": { \"three\": \"https://cdn.jsdelivr.net/npm/three@0.160.0/build/three.module.js\" } }\n"
                   "</script>\n"
                   "<script type=\"module\">\n"
                   "// Frame of the tank.\n"
                   "const TANK = { w: 34, baseY: 17 };\n"
                   "\n"
                   "function canvasTex(w, h, draw) {\n"
                   "  const c = document.createElement('canvas');\n"
                   "  draw(c.getContext('2d'), w, h);\n"
                   "  return c;\n"
                   "}\n"
                   "\n"
                   "const sandTex = canvasTex(256, 256, (g) => {\n"
                   "  g.fillStyle = '#d9bd8a';\n"
                   "});\n"
                   "\n"
                   "function spawnFish(idx) {\n"
                   "  return idx;\n"
                   "}\n"
                   "\n"
                   "spawnFish(1);\n"
                   "window.__tank = { baseY: TANK.baseY };\n"
                   "</script>\n"
                   "</body>\n"
                   "</html>\n")
        && putFile(root, "site/fish.js",
                   "// One fish in the tank.\n"
                   "class Fish {\n"
                   "  constructor(idx) {\n"
                   "    this.idx = idx;\n"
                   "  }\n"
                   "\n"
                   "  // Position over time.\n"
                   "  swim(t) {\n"
                   "    return Math.sin(t) + this.idx;\n"
                   "  }\n"
                   "}\n"
                   "\n"
                   "const RATIO = 0.5;\n"
                   "const scale = (v) => v * RATIO;\n"
                   "const note = \"function ghost() {}\";\n"
                   "const tmpl = `lead\n"
                   "function ghost() {\n"
                   "tail`;\n"
                   "/* head */ function mid() {}\n"
                   "mid(1);\n"
                   "class Guppy {\n"
                   "float(t)\n"
                   "{\n"
                   "return t;\n"
                   "}\n"
                   "}\n"
                   "g = new Guppy();\n"
                   "g.float(2);\n"
                   "var lead = 1; /* start\n"
                   "function phantom() {\n"
                   "end */\n"
                   "request.onload = function (event) {\n"
                   "  event.preventDefault();\n"
                   "};\n"
                   "\n"
                   "function boot() {\n"
                   "  const fish = new Fish(1);\n"
                   "  fish.swim(scale(2));\n"
                   "  spawnFish(2);\n"
                   "}\n"
                   "\n"
                   "function tank() {\n"
                   "  return TANK.baseY;\n"
                   "}\n"
                   "\n"
                   "boot();\n");
}

void testHtmlInline(const QString &root)
{
    // The call inside the script region opens the function defined in the same file.
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.html"));
    const LangDef def = hitAt(root, "site/fish.html", lines, "const sandTex = canvasTex", "canvasTex");
    CHECK(def.found());
    CHECK(def.path == QLatin1String("site/fish.html"));
    CHECK(def.line == lineOf(lines, QLatin1String("function canvasTex")));
    CHECK(def.comment.isEmpty());
}

// A one-line <script> region still walks its code, and the opening line's
// code after the tag is never swallowed by the tag.
void testScriptShared(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.html"));
    const LangDef def = hitAt(root, "site/fish.html", lines, "<script>document.write(inline)</script>", "inline");
    CHECK(def.found());
    CHECK(def.path == QLatin1String("site/fish.html"));
    CHECK(def.line == lineOf(lines, QLatin1String("<script>var inline = 3</script>")));
}

// `function (event) {` names nothing: the paren ends the keyword's name gap.
void testAnonFn(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef def = hitAt(root, "site/fish.js", lines, "function (event) {", "event");
    CHECK(!def.found());
}

void testTankProp(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.html"));
    const LangDef def = hitAt(root, "site/fish.html", lines, "window.__tank = { baseY", "baseY", "TANK");
    CHECK(def.found());
    CHECK(def.line == lineOf(lines, QLatin1String("const TANK")));
    CHECK(def.owner == QLatin1String("TANK"));
}

void testMarkupStaysPlain(const QString &root)
{
    const LangDef fake = lookupDef(spotAt(root, "site/fish.html", 1, 0, "fake"));
    CHECK(!fake.found());
    const LangDef fake2 = lookupDef(spotAt(root, "site/fish.html", 1, 0, "fake2"));
    CHECK(!fake2.found());
}

void testImportmapStaysPlain(const QString &root)
{
    const LangDef def = lookupDef(spotAt(root, "site/fish.html", 1, 0, "imports"));
    CHECK(!def.found());
}

void testStringDeclStaysPlain(const QString &root)
{
    // Neither the string nor the multi-line template literal indexes a def.
    const LangDef def = lookupDef(spotAt(root, "site/fish.js", 1, 0, "ghost"));
    CHECK(!def.found());
}

void testBlockCommentDecl(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef mid = hitAt(root, "site/fish.js", lines, "mid(1);", "mid");
    CHECK(mid.found());
    CHECK(mid.path == QLatin1String("site/fish.js"));
}

// A method whose brace sits on the next line still records and opens.
void testHeldMethod(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef floatDef = hitAt(root, "site/fish.js", lines, "g.float(2);", "float");
    CHECK(floatDef.found());
    CHECK(floatDef.path == QLatin1String("site/fish.js"));
    CHECK(floatDef.signature.contains(QLatin1String("float(t)")));
}

// A comment opening after code never lets its lines index a phantom def.
void testBlockAfterCode(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef phantom = hitAt(root, "site/fish.js", lines, "function phantom() {", "phantom");
    CHECK(!phantom.found());
    const LangDef end = hitAt(root, "site/fish.js", lines, "end */", "end");
    CHECK(!end.found());
}

void testCrossFile(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef def = hitAt(root, "site/fish.js", lines, "return TANK.baseY", "baseY", "TANK");
    CHECK(def.found());
    CHECK(def.path == QLatin1String("site/fish.html"));
    CHECK(def.owner == QLatin1String("TANK"));
}

void testArrow(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef def = hitAt(root, "site/fish.js", lines, "fish.swim(scale(2))", "scale");
    CHECK(def.found());
    CHECK(def.line == lineOf(lines, QLatin1String("const scale = (v) => v * RATIO;")));
}

void testMethod(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef def = hitAt(root, "site/fish.js", lines, "fish.swim(scale(2))", "swim", "fish");
    CHECK(def.found());
    CHECK(def.line == lineOf(lines, QLatin1String("swim(t) {")));
    CHECK(def.comment.contains(QLatin1String("Position over time")));
}

void testClass(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef def = hitAt(root, "site/fish.js", lines, "new Fish(1)", "Fish");
    CHECK(def.found());
    CHECK(def.line == lineOf(lines, QLatin1String("class Fish {")));
}

void testUseOfCall(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.js"));
    const LangDef use = useAt(root, "site/fish.js", lines, "function boot() {", "boot");
    CHECK(use.found());
    CHECK(use.line == lineOf(lines, QLatin1String("boot();")));
}

void testUseAcrossFiles(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("site/fish.html"));
    const LangDef use = useAt(root, "site/fish.html", lines, "function spawnFish", "spawnFish");
    CHECK(use.found());
    CHECK(use.path == QLatin1String("site/fish.html"));
    CHECK(use.line == lineOf(lines, QLatin1String("spawnFish(1);")));
}

void checkTune(const LangTune *html)
{
    CHECK(tuneKind(html, SynKind::Method));
    CHECK(tuneKind(html, SynKind::Variable));
    CHECK(tuneKind(html, SynKind::Type));
    CHECK(!tuneKind(html, SynKind::Keyword));
}

void testTune()
{
    const LangTune *html = langTune(Lang::Html);
    const LangTune *js = langTune(Lang::Js);
    CHECK(html != nullptr);
    CHECK(js != nullptr);
    CHECK(html != js);
    checkTune(html);
}

void testNavLang()
{
    CHECK(sameNavLang(Lang::Js, QStringLiteral("a.html")));
    CHECK(sameNavLang(Lang::Js, QStringLiteral("a.js")));
    CHECK(!sameNavLang(Lang::Ruby, QStringLiteral("a.html")));
}

int jsNavDefs(const QString &root)
{
    testHtmlInline(root);
    testScriptShared(root);
    testAnonFn(root);
    testBlockCommentDecl(root);
    testBlockAfterCode(root);
    testHeldMethod(root);
    testTankProp(root);
    testCrossFile(root);
    testArrow(root);
    testMethod(root);
    testClass(root);
    return g_fails;
}

int jsNavPlain(const QString &root)
{
    testMarkupStaysPlain(root);
    testImportmapStaysPlain(root);
    testStringDeclStaysPlain(root);
    testUseOfCall(root);
    testUseAcrossFiles(root);
    testTune();
    testNavLang();
    return g_fails;
}

} // namespace

int jsNavTests()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    CHECK(dir.isValid());
    CHECK(seedRepo(root));
    warmLang(root);
    jsNavDefs(root);
    jsNavPlain(root);
    return g_fails;
}
