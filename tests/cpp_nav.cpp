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

int colOf(const QString &text, const QString &name)
{
    return text.indexOf(name);
}

QStringList scanLines(const QString &root)
{
    return linesFor(root, QStringLiteral("src/scan.cpp"));
}

bool probeLine(const QStringList &lines, const char *needle, int *line)
{
    *line = lineOf(lines, QLatin1String(needle));
    if (*line > 0)
        return true;
    qCritical() << "miss" << needle;
    ++g_fails;
    return false;
}

LangDef hitAt(const QString &root, const char *path, const QStringList &lines, const char *needle, const char *name,
              const char *receiver = "")
{
    int line = 0;
    if (!probeLine(lines, needle, &line))
        return {};
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.column = colOf(lines.at(line - 1), name);
    spot.name = name;
    spot.receiver = receiver;
    return lookupDef(spot);
}

bool seedNavs(const QString &root)
{
    return putFile(root, "src/near.cpp",
                   "int check(int value)\n"
                   "{\n"
                   "    return value;\n"
                   "}\n")
           && putFile(root, "src/block.cpp",
                      "/* A documented scan walks\n"
                      "int phantom(int v) { return v; }\n"
                      "*/\n"
                      "int real(int v)\n"
                      "{\n"
                      "    int wide = v + 1; /* } */\n"
                      "    return wide;\n"
                      "}\n"
                      "int after(int v)\n"
                      "{\n"
                      "    /* flips to\n"
                      "    real(v);\n"
                      "    */\n"
                      "    return real(v) + phantom(0);\n"
                      "}\n"
                      "struct Ghost\n"
                      "/* note\n"
                      "{ a brace in text\n"
                      "*/\n"
                      ";\n"
                      "struct Ghost *ghost = nullptr;\n");
}

bool seedRepo(const QString &root)
{
    return putFile(root, "include/ui.hpp",
                   "#pragma once\n"
                   "class QWidget;\n"
                   "struct Rule {\n"
                   "    int kind;\n"
                   "};\n"
                   "enum class SynKind { Plain, Comment, String };\n"
                   "enum class Tone\n"
                   "{\n"
                   "    Low,\n"
                   "    High\n"
                   "};\n"
                   "using Id = int;\n"
                   "class Painter {\n"
                   "public:\n"
                   "    void draw(int x);\n"
                   "    int width = 0;\n"
                   "};\n"
                   "int eatTriple(const char *text, int index);\n")
        && putFile(root, "src/scan.cpp",
                   "#include \"ui.hpp\"\n"
                   "namespace {\n"
                   "int hidden() { return 1; }\n"
                   "}\n"
                   "// Skips a quoted run.\n"
                   "int eatTriple(const char *text, int index)\n"
                   "{\n"
                   "    return index + 1;\n"
                   "}\n"
                   "int takeText(const char *text, int index, const Rule &rule)\n"
                   "{\n"
                   "    if (const int next = eatTriple(text, index); next != index)\n"
                   "        return next;\n"
                   "    return index;\n"
                   "}\n"
                   "int htmlTagEnd(const char *text, int index)\n"
                   "{\n"
                   "    const int gt = text[index];\n"
                   "    return gt < 0 ? 0 : gt + 1;\n"
                   "}\n"
                   "void Painter::draw(int x)\n"
                   "{\n"
                   "    width = x;\n"
                   "}\n"
                   "void paint(Painter &painter)\n"
                   "{\n"
                   "    painter.draw(painter.width);\n"
                   "}\n"
                   "int splitCall(\n"
                   "    int index)\n"
                   "{\n"
                   "    return index;\n"
                   "}\n"
                   "int runSplit()\n"
                   "{\n"
                   "    return splitCall(1);\n"
                   "}\n")
        && seedNavs(root)
        && putFile(root, "lib/far.cpp",
                   "int check(int value)\n"
                   "{\n"
                   "    return value + 1;\n"
                   "}\n")
        && putFile(root, "src/call.cpp",
                   "int check(int value);\n"
                   "int run()\n"
                   "{\n"
                   "    return check(1);\n"
                   "}\n")
        && putFile(root, "include/QPainter.hpp",
                   "#pragma once\n"
                   "class QPainter {\n"
                   "public:\n"
                   "    void draw();\n"
                   "};\n")
        && putFile(root, "include/draw.hpp",
                   "#pragma once\n"
                   "#include <QColor>\n")
        && putFile(root, "src/qt.cpp",
                   "#include \"draw.hpp\"\n"
                   "#include \"QPainter.hpp\"\n"
                   "#include <QPainter>\n"
                   "#include <QString>\n"
                   "void show(QPainter &painter, const QString &text, const QColor &color)\n"
                   "{\n"
                   "    painter.draw();\n"
                   "}\n")
        && putFile(root, "include/view.hpp",
                   "#pragma once\n"
                   "class QMenu;\n"
                   "void openMenu(QMenu *menu);\n")
        && putFile(root, "src/view.cpp",
                   "#include \"view.hpp\"\n"
                   "#include <QMenu>\n"
                   "void openMenu(QMenu *menu)\n"
                   "{\n"
                   "}\n")
        && putFile(root, "src/lower.cpp",
                   "#include \"rule.hpp\"\n"
                   "int take()\n"
                   "{\n"
                   "    return rule;\n"
                   "}\n")
        && putFile(root, "include/box.hpp",
                   "#pragma once\n"
                   "#include <QString>\n"
                   "struct Box {\n"
                   "    Map<QString, int> items;\n"
                   "    QString title;\n"
                   "};\n");
}

void testCall(const QString &root)
{
    const QStringList lines = scanLines(root);
    const LangDef def = hitAt(root, "src/scan.cpp", lines, "eatTriple(text", "eatTriple");
    CHECK(def.path == QLatin1String("src/scan.cpp"));
    CHECK(def.line == lineOf(lines, QLatin1String("int eatTriple")));
}

void testCallText(const QString &root)
{
    const LangDef def = hitAt(root, "src/scan.cpp", scanLines(root), "eatTriple(text", "eatTriple");
    CHECK(def.signature.contains(QLatin1String("int eatTriple(const char *text, int index)")));
    CHECK(def.comment.contains(QLatin1String("Skips a quoted run")));
    CHECK(def.body.contains(QLatin1String("return index + 1")));
}

void testType(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/scan.cpp"));
    const int line = lineOf(lines, QStringLiteral("const Rule &rule"));
    const LangDef def = lookupDef(spotAt(root, "src/scan.cpp", line, colOf(lines.at(line - 1), QStringLiteral("Rule")), "Rule"));
    CHECK(def.path == QLatin1String("include/ui.hpp"));
    CHECK(def.signature.startsWith(QLatin1String("struct Rule")));
}

void testEnum(const QString &root)
{
    const LangDef kind = lookupDef(spotAt(root, "src/scan.cpp", 1, 0, "SynKind"));
    CHECK(kind.path == QLatin1String("include/ui.hpp"));
    CHECK(kind.signature.contains(QLatin1String("enum class SynKind")));
    const LangDef value = lookupDef(spotAt(root, "src/scan.cpp", 1, 0, "Comment", "SynKind"));
    CHECK(value.path == QLatin1String("include/ui.hpp"));
    CHECK(value.owner == QLatin1String("SynKind"));
}

void testAlias(const QString &root)
{
    const LangDef def = lookupDef(spotAt(root, "src/scan.cpp", 1, 0, "Id"));
    CHECK(def.signature.contains(QLatin1String("using Id")));
}

void testForward(const QString &root)
{
    CHECK(!lookupDef(spotAt(root, "include/ui.hpp", 2, 6, "QWidget")).found());
}

void testInclude(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/qt.cpp"));
    const LangDef text = hitAt(root, "src/qt.cpp", lines, "const QString &text", "QString");
    CHECK(text.path == QLatin1String("src/qt.cpp"));
    CHECK(text.line == lineOf(lines, QLatin1String("#include <QString>")));
    CHECK(text.signature.contains(QLatin1String("#include <QString>")));
}

void testHeaderInclude(const QString &root)
{
    const LangDef color =
        hitAt(root, "src/qt.cpp", linesFor(root, QStringLiteral("src/qt.cpp")), "const QColor &color", "QColor");
    CHECK(color.path == QLatin1String("include/draw.hpp"));
    CHECK(color.signature.contains(QLatin1String("#include <QColor>")));
}

void testOwnType(const QString &root)
{
    const LangDef def =
        hitAt(root, "src/qt.cpp", linesFor(root, QStringLiteral("src/qt.cpp")), "QPainter &painter", "QPainter");
    CHECK(def.path == QLatin1String("include/QPainter.hpp"));
    CHECK(def.signature.startsWith(QLatin1String("class QPainter")));
}

void testPairInclude(const QString &root)
{
    const LangDef def =
        hitAt(root, "include/view.hpp", linesFor(root, QStringLiteral("include/view.hpp")), "QMenu *menu", "QMenu");
    CHECK(def.path == QLatin1String("src/view.cpp"));
    CHECK(def.signature.contains(QLatin1String("#include <QMenu>")));
}

void testLowerInclude(const QString &root)
{
    const LangDef def =
        hitAt(root, "src/lower.cpp", linesFor(root, QStringLiteral("src/lower.cpp")), "return rule", "rule");
    CHECK(!def.found());
}

void testTemplateInclude(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("include/box.hpp"));
    const LangDef def = hitAt(root, "include/box.hpp", lines, "QString title", "QString");
    CHECK(def.path == QLatin1String("include/box.hpp"));
    CHECK(def.line == lineOf(lines, QLatin1String("#include <QString>")));
    CHECK(def.signature.contains(QLatin1String("#include <QString>")));
}

// The include line itself opens the header it names: its path, line 1, whole file.
LangDef selfHit(const QString &root, const QStringList &lines, const char *needle, const char *stem,
                const char *path)
{
    const LangDef def = hitAt(root, "src/qt.cpp", lines, needle, stem);
    CHECK(def.path == QLatin1String(path));
    CHECK(def.whole);
    CHECK(def.line == 1);
    return def;
}

// Hovering the include line itself opens the file it names, lower or upper case,
// ahead of any same-named symbol the header may hold. The popup previews the
// whole header, the way a module def shows its body, and the place label omits
// the line.
void testIncludeSelf(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/qt.cpp"));
    const LangDef draw = selfHit(root, lines, "#include \"draw.hpp\"", "draw", "include/draw.hpp");
    CHECK(draw.signature == QLatin1String("#pragma once"));
    CHECK(draw.body == QLatin1String("#pragma once\n#include <QColor>\n"));
    selfHit(root, lines, "#include \"QPainter.hpp\"", "QPainter", "include/QPainter.hpp");
}

void testLocal(const QString &root)
{
    const QStringList lines = scanLines(root);
    const LangDef def = hitAt(root, "src/scan.cpp", lines, "return gt", "gt");
    CHECK(def.line == lineOf(lines, QLatin1String("const int gt")));
    CHECK(def.signature.contains(QLatin1String("const int gt")));
}

void testLocalQuiet(const QString &root)
{
    const LangDef def = hitAt(root, "src/scan.cpp", scanLines(root), "const int gt", "gt");
    CHECK(!def.found());
}

void testParam(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/scan.cpp"));
    const int use = lineOf(lines, QStringLiteral("text[index]"));
    const LangDef def = lookupDef(spotAt(root, "src/scan.cpp", use, colOf(lines.at(use - 1), QStringLiteral("index")), "index"));
    CHECK(def.signature.contains(QLatin1String("int htmlTagEnd")));
    CHECK(def.signature.contains(QLatin1String("int index")));
}

void testField(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/scan.cpp"));
    const int use = lineOf(lines, QStringLiteral("width = x"));
    const LangDef def = lookupDef(spotAt(root, "src/scan.cpp", use, colOf(lines.at(use - 1), QStringLiteral("width")), "width"));
    CHECK(def.path == QLatin1String("include/ui.hpp"));
    CHECK(def.signature.contains(QLatin1String("int width")));
}

void testMethod(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/scan.cpp"));
    const int use = lineOf(lines, QStringLiteral("painter.draw"));
    const int column = colOf(lines.at(use - 1), QStringLiteral("draw"));
    const LangDef def = lookupDef(spotAt(root, "src/scan.cpp", use, column, "draw", "painter"));
    CHECK(def.signature.contains(QLatin1String("Painter::draw")));
}

void testNear(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/call.cpp"));
    const int use = lineOf(lines, QStringLiteral("return check"));
    const LangDef def = lookupDef(spotAt(root, "src/call.cpp", use, colOf(lines.at(use - 1), QStringLiteral("check")), "check"));
    CHECK(def.path == QLatin1String("src/near.cpp"));
}

void testSplit(const QString &root)
{
    const LangDef def = hitAt(root, "src/scan.cpp", scanLines(root), "splitCall(1)", "splitCall");
    CHECK(def.signature.contains(QLatin1String("int splitCall")));
    CHECK(def.body.contains(QLatin1String("return index")));
}

void testSplitParam(const QString &root)
{
    const LangDef def = hitAt(root, "src/scan.cpp", scanLines(root), "splitCall(1)", "splitCall");
    CHECK(def.signature.contains(QLatin1String("int index")));
}

void testTone(const QString &root)
{
    const LangDef value = lookupDef(spotAt(root, "include/ui.hpp", 1, 0, "Low", "Tone"));
    CHECK(value.owner == QLatin1String("Tone"));
}

LangSpot defSpotOf(const QString &root, const char *path, const QStringList &lines, const char *needle, const char *name)
{
    const int line = lineOf(lines, QLatin1String(needle));
    return spotAt(root, path, line, colOf(lines.at(line - 1), QLatin1String(name)), name);
}

void testQuietDef(const QString &root)
{
    CHECK(!lookupDef(defSpotOf(root, "src/scan.cpp", scanLines(root), "int eatTriple", "eatTriple")).found());
}

void testCite(const QString &root)
{
    const LangSpot spot = defSpotOf(root, "src/scan.cpp", scanLines(root), "int eatTriple", "eatTriple");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.found());
    CHECK(use.path == QLatin1String("src/scan.cpp"));
    CHECK(use.signature.contains(QLatin1String("eatTriple(text")));
}

QString repoRoot()
{
    QDir dir(QFileInfo(QStringLiteral(__FILE__)).dir());
    return dir.cdUp() ? dir.absolutePath() : QString();
}

QStringList repoScan(const QString &root)
{
    return linesFor(root, QStringLiteral("src/syntax/SyntaxScan.cpp"));
}

void testRepoCall(const QString &root)
{
    const LangDef eat = hitAt(root, "src/syntax/SyntaxScan.cpp", repoScan(root), "eatTriple(", "eatTriple");
    CHECK(eat.path == QLatin1String("src/syntax/SyntaxText.cpp"));
    CHECK(eat.body.contains(QLatin1String("tripleAt")));
}

void testRepoType(const QString &root)
{
    const LangDef rule = hitAt(root, "src/syntax/SyntaxScan.cpp", repoScan(root), "const Rule &rule", "Rule");
    CHECK(rule.path == QLatin1String("src/syntax/SyntaxRule.hpp"));
    CHECK(rule.signature.startsWith(QLatin1String("struct Rule")));
}

void testRepoLocal(const QString &root)
{
    const QStringList scan = linesFor(root, QStringLiteral("src/syntax/SyntaxRule.hpp"));
    const LangDef gt = hitAt(root, "src/syntax/SyntaxRule.hpp", scan, "return gt", "gt");
    CHECK(gt.line == lineOf(scan, QLatin1String("const int gt")));
}

void testRepoMiss(const QString &root)
{
    const LangDef missed = hitAt(root, "src/syntax/SyntaxScan.cpp", repoScan(root), ".indexOf", "indexOf", "text");
    CHECK(!missed.found());
}

void testRepoInclude(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/preview/PicZoom.cpp"));
    const LangDef painter = hitAt(root, "src/preview/PicZoom.cpp", lines, "void drawGlass(QPainter", "QPainter");
    CHECK(painter.path == QLatin1String("src/preview/PicZoom.cpp"));
    CHECK(painter.signature.contains(QLatin1String("#include <QPainter>")));
    const LangDef color = hitAt(root, "src/preview/PicZoom.cpp", lines, "QColor(20, 20, 20)", "QColor");
    CHECK(color.path == QLatin1String("src/diff/DiffColors.hpp"));
    CHECK(color.signature.contains(QLatin1String("#include <QColor>")));
}

void testRepoQString(const QString &root)
{
    const LangDef text =
        hitAt(root, "src/cpp/CppNav.hpp", linesFor(root, QStringLiteral("src/cpp/CppNav.hpp")), "QString owner", "QString");
    CHECK(text.signature.contains(QLatin1String("#include <QString>")));
}

// A def-shaped line inside a block comment never indexes, and neither does
// a type whose only brace sits in a comment.
void testBlockComment(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/block.cpp"));
    CHECK(!hitAt(root, "src/block.cpp", lines, "return real(v) + phantom(0);", "phantom").found());
    CHECK(!hitAt(root, "src/block.cpp", lines, "struct Ghost *ghost = nullptr;", "Ghost").found());
}

// A call inside a comment interior never hijacks the flip to a use.
void testBlockFlip(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/block.cpp"));
    const int at = lineOf(lines, QLatin1String("int real(int v)"));
    const LangSpot back =
        spotAt(root, "src/block.cpp", at, colOf(lines.at(at - 1), QStringLiteral("real")), "real");
    const LangDef flip = lookupUse(back);
    CHECK(flip.line == lineOf(lines, QLatin1String("return real(v) + phantom(0);")));
}

// A brace or a close inside the comment never truncates the function around it.
void testBlockCorrupt(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/block.cpp"));
    const LangDef wide = hitAt(root, "src/block.cpp", lines, "return wide;", "wide");
    CHECK(wide.found());
    CHECK(wide.line == lineOf(lines, QLatin1String("int wide = v + 1;")));
    const LangDef real = hitAt(root, "src/block.cpp", lines, "return real(v) + phantom(0);", "real");
    CHECK(real.found());
    CHECK(real.body.contains(QLatin1String("return wide;")));
}

// The C++ layer probing itself: a template angle type and an enum member.
void testDogFeedTypes(const QString &root)
{
    const QStringList bind = linesFor(root, QStringLiteral("src/cpp/CppBind.cpp"));
    const LangDef angle = hitAt(root, "src/cpp/CppBind.cpp", bind, "QList<CppBind> *scopes", "CppBind");
    CHECK(angle.path == QLatin1String("src/cpp/CppNav.hpp"));
    const QStringList tune = linesFor(root, QStringLiteral("src/cpp/CppTune.cpp"));
    const LangDef item = hitAt(root, "src/cpp/CppTune.cpp", tune, ".lang = Lang::Cpp,", "Cpp", "Lang");
    CHECK(item.path == QLatin1String("src/syntax/SyntaxRule.hpp"));
}

// Hovering a definition line flips to a use of that definition.
void testDogFeedFlip(const QString &root)
{
    const QStringList walk = linesFor(root, QStringLiteral("src/cpp/CppWalk.cpp"));
    const LangDef held = hitAt(root, "src/cpp/CppWalk.cpp", walk, "popFrame(note, line);", "popFrame");
    const LangSpot back = spotAt(root, "src/cpp/CppWalk.cpp", held.line,
                                 walk.at(held.line - 1).indexOf(QStringLiteral("void popFrame")), "popFrame");
    const LangDef flip = lookupUse(back);
    CHECK(flip.found());
    CHECK(flip.signature.contains(QLatin1String("popFrame(note")));
}

// A held two-line popup keeps its parameter tail, and an anonymous-namespace
// helper resolves like any other.
void testDogFeedHeld(const QString &root)
{
    const QStringList step = linesFor(root, QStringLiteral("src/js/JsStep.cpp"));
    const LangDef popup = hitAt(root, "src/js/JsStep.cpp", step, "jsBodyFresh(note, line, code, trimmed, name, kind);",
                                "jsBodyFresh");
    CHECK(popup.signature.contains(QLatin1String("char kind)")));
    const LangDef hold = hitAt(root, "src/cpp/CppStep.cpp", linesFor(root, QStringLiteral("src/cpp/CppStep.cpp")),
                               "hold(note, next, code);", "hold");
    CHECK(hold.path == QLatin1String("src/cpp/CppStep.cpp"));
}

// Hover probes over this repository: the shared chooser, the shared note
// file, the Go and JS step layers, and a header field across files.
LangDef probeDef(const QString &root, const char *file, const char *needle, const char *name)
{
    return hitAt(root, file, linesFor(root, QLatin1String(file)), needle, name);
}

void testDogFeed(const QString &root)
{
    struct Probe {
        const char *file;
        const char *needle;
        const char *name;
        const char *defPath;
    };
    const QList<Probe> probes = {
        {"src/lang/LangPick.cpp", "const LangDef typed = langTypePick(pool, spot, tune);", "langTypePick",
         "src/lang/LangPick.cpp"},
        {"src/go/GoTune.cpp", "return langChoose(hits, spot, goLayer());", "langChoose", "src/lang/LangPick.cpp"},
        {"src/cpp/CppSpot.cpp", "cppFuncAt(cppFuncs(lines), spot.line);", "cppFuncAt", "src/cpp/CppRange.cpp"},
        {"src/cpp/CppWalk.cpp", "popFrame(note, line);", "popFrame", "src/cpp/CppWalk.cpp"},
        {"src/go/GoStep.cpp", "goParens(code) > 0;", "goParens", "src/go/GoWord.cpp"},
        {"src/js/JsStep.cpp", "return jsHeldLine(note, code, trimmed, name, kind);", "jsHeldLine", "src/js/JsStep.cpp"},
        {"src/go/GoStep.cpp", "langBraces(&note->stack, code, 0);", "langBraces", "src/lang/LangNote.cpp"},
        {"src/js/JsStep.cpp", "jsHoldSig(note, trimmed, name, kind);", "jsHoldSig", "src/js/JsStep.cpp"},
        {"src/go/GoStep.cpp", "note->cont = (top.kind == 't'", "cont", "src/go/GoNav.hpp"},
    };
    for (const Probe &probe : probes) {
        const LangDef def = probeDef(root, probe.file, probe.needle, probe.name);
        CHECK(def.found());
        if (!def.found()) {
            qCritical() << "probe miss" << probe.file << probe.name;
            continue;
        }
        CHECK(def.path == QLatin1String(probe.defPath));
    }
}

void testRepoCite(const QString &root)
{
    const QStringList lines = linesFor(root, QStringLiteral("src/diff/DiffGutter.cpp"));
    const LangSpot spot = defSpotOf(root, "src/diff/DiffGutter.cpp", lines, "void DiffCanvas::measureGutters",
                                    "measureGutters");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.found());
    CHECK(use.path != QLatin1String("src/diff/DiffGutter.cpp"));
    CHECK(use.signature.contains(QLatin1String("measureGutters()")));
}

void runRepo(const QString &root)
{
    warmLang(root);
    testRepoCall(root);
    testRepoType(root);
    testRepoLocal(root);
    testRepoMiss(root);
    testRepoCite(root);
    testRepoInclude(root);
    testRepoQString(root);
    testDogFeedTypes(root);
    testDogFeedFlip(root);
    testDogFeedHeld(root);
    testDogFeed(root);
}

void testRepo()
{
    const QString root = repoRoot();
    if (!QFileInfo(root + QStringLiteral("/src/syntax/SyntaxText.cpp")).isFile())
        return;
    runRepo(root);
}

} // namespace

void runTypes(const QString &root)
{
    testBlockComment(root);
    testBlockCorrupt(root);
    testBlockFlip(root);
    testType(root);
    testEnum(root);
    testAlias(root);
    testForward(root);
    testInclude(root);
    testHeaderInclude(root);
    testOwnType(root);
    testPairInclude(root);
    testLowerInclude(root);
    testTemplateInclude(root);
    testIncludeSelf(root);
    testTone(root);
}

void runNames(const QString &root)
{
    testCall(root);
    testCallText(root);
    testLocal(root);
    testLocalQuiet(root);
    testParam(root);
    testField(root);
    testMethod(root);
    testNear(root);
}

void runRest(const QString &root)
{
    testSplit(root);
    testSplitParam(root);
    testQuietDef(root);
    testCite(root);
    testRepo();
}

int cppNavTests()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    CHECK(dir.isValid());
    CHECK(seedRepo(root));
    warmLang(root);
    runTypes(root);
    runNames(root);
    runRest(root);
    return g_fails;
}
