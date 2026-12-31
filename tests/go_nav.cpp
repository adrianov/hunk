// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"

#include <QDebug>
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

LangSpot spotAt(const QString &root, const char *path, int line, int column, const char *name)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.column = column;
    spot.name = QLatin1String(name);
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

QStringList goLines(const QString &root, const char *name)
{
    QFile file(QDir(root).filePath(QLatin1String(name)));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
}

LangDef hitIn(const QString &root, const char *path, const QStringList &lines, const char *needle, const char *name)
{
    const int line = lineOf(lines, QLatin1String(needle));
    const int column = colOf(lines.at(line - 1), QLatin1String(name));
    return lookupDef(spotAt(root, path, line, column, name));
}

bool seedRepo(const QString &root)
{
    return putFile(root, "store.go",
                   "package shop\n"
                   "\n"
                   "// MaxRows caps the rows a page loads.\n"
                   "const MaxRows = 40\n"
                   "\n"
                   "// Verbose turns on the client logging.\n"
                   "var (\n"
                   "\tVerbose = false\n"
                   "\tLimit   = MaxRows\n"
                   ")\n"
                   "\n"
                   "// Item is one shop item row.\n"
                   "type Item struct {\n"
                   "\t// SKU holds the stock number.\n"
                   "\tSKU  string\n"
                   "\tTags []string\n"
                   "}\n"
                   "\n"
                   "// Loader loads saved rows.\n"
                   "type Loader interface {\n"
                   "\t// Load reads the rows for one page.\n"
                   "\tLoad(page int,\n"
                   "\t     strict bool) ([]Item, error)\n"
                   "}\n"
                   "\n"
                   "// Row is a type alias for the stored bytes.\n"
                   "type Row = []byte\n"
                   "\n"
                   "// Store keeps the items.\n"
                   "type Store struct {\n"
                   "\trows []Item\n"
                   "}\n"
                   "\n"
                   "// Load reads the rows for one page and merges the tags.\n"
                   "func (s *Store) Load(page int,\n"
                   "\t\twidths map[string]int,\n"
                   "\t\tstrict bool) ([]Item, error) {\n"
                   "\trows := s.rows\n"
                   "\treturn rows, nil\n"
                   "}\n"
                   "\n"
                   "// Save writes one item through the loader.\n"
                   "func (s *Store) Save(item Item) error {\n"
                   "\ts.rows = append(s.rows, item)\n"
                   "\treturn nil\n"
                   "}\n"
                   "\n"
                   "// LoadDocs documents a def inside a comment.\n"
                   "//\n"
                   "//\tfunc ghost() {\n"
                   "//\t\tnever indexed\n"
                   "//\t}\n")
        && putFile(root, "app.go",
                   "package shop\n"
                   "\n"
                   "// Page builds one page of items through the store.\n"
                   "func Page(store *Store, page int) []Item {\n"
                   "\tloader := Loader(store)\n"
                   "\trows, _ := loader.Load(page, true)\n"
                   "\treturn rows\n"
                   "}\n"
                   "\n"
                   "func use() {\n"
                   "\ts := &Store{}\n"
                   "\tloader := Loader(store)\n"
                   "\tloader.Load(1)\n"
                   "\tnote := \"Save()\"\n"
                   "\tusage := `before\n"
                   "\tfunc ghost() {\n"
                   "\tafter`\n"
                   "\ts.Save(Item{SKU: \"x\"})\n"
                   "\t_ = MaxRows\n"
                   "\t_ = Verbose\n"
                   "\t_ = Row(nil)\n"
                   "\t_ = Limit\n"
                   "\t_ = touch()\n"
                   "\t_ = part()\n"
                   "}\n"
                   "\n"
                   "/* inline */ func touch() {}\n"
                   "\n"
                   "/* spans\n"
                   "lines */ func part() {}\n"
                   "\n"
                   "total := 1 /* start\n"
                   "func phantom() {\n"
                   "end */\n");
}

// A capitalized use opens the interface its name names.
void testInterface(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef loader = hitIn(root, "app.go", app, "loader := Loader(store)", "Loader");
    CHECK(loader.path == QLatin1String("store.go"));
    CHECK(loader.signature.startsWith(QLatin1String("type Loader interface")));
    CHECK(loader.comment == QLatin1String("// Loader loads saved rows."));
}

void testStruct(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef item = hitIn(root, "app.go", app, "s.Save(Item{SKU: \"x\"})", "Item");
    CHECK(item.path == QLatin1String("store.go"));
    CHECK(item.signature.startsWith(QLatin1String("type Item struct")));
    CHECK(item.comment == QLatin1String("// Item is one shop item row."));
}

// A method opens through its receiver, and its multi-line signature joins.
void testFunc(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef load = hitIn(root, "app.go", app, "loader.Load(page, true)", "Load");
    CHECK(load.path == QLatin1String("store.go"));
    CHECK(load.owner == QLatin1String("Store"));
    CHECK(load.comment == QLatin1String("// Load reads the rows for one page and merges the tags."));
    CHECK(load.signature
          == QLatin1String("func (s *Store) Load(page int, widths map[string]int, strict bool) ([]Item, error) {"));
}

void testMethod(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef save = hitIn(root, "app.go", app, "s.Save(Item{SKU: \"x\"})", "Save");
    CHECK(save.path == QLatin1String("store.go"));
    CHECK(save.owner == QLatin1String("Store"));
    CHECK(save.comment == QLatin1String("// Save writes one item through the loader."));
}

void testConst(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef maxRows = hitIn(root, "app.go", app, "_ = MaxRows", "MaxRows");
    CHECK(maxRows.path == QLatin1String("store.go"));
    CHECK(maxRows.signature == QLatin1String("const MaxRows = 40"));
    CHECK(maxRows.comment == QLatin1String("// MaxRows caps the rows a page loads."));
}

// Group entries record their own line, and inherit the group doc when bare.
void testGroup(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef verbose = hitIn(root, "app.go", app, "_ = Verbose", "Verbose");
    CHECK(verbose.path == QLatin1String("store.go"));
    CHECK(verbose.signature == QLatin1String("Verbose = false"));
    CHECK(verbose.comment == QLatin1String("// Verbose turns on the client logging."));
    const LangDef limit = hitIn(root, "app.go", app, "_ = Limit", "Limit");
    CHECK(limit.path == QLatin1String("store.go"));
    CHECK(limit.signature == QLatin1String("Limit   = MaxRows"));
}

void testField(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef sku = hitIn(root, "app.go", app, "s.Save(Item{SKU: \"x\"})", "SKU");
    CHECK(sku.path == QLatin1String("store.go"));
    CHECK(sku.owner == QLatin1String("Item"));
    CHECK(sku.comment == QLatin1String("// SKU holds the stock number."));
}

void testAlias(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef row = hitIn(root, "app.go", app, "_ = Row(nil)", "Row");
    CHECK(row.path == QLatin1String("store.go"));
    CHECK(row.signature == QLatin1String("type Row = []byte"));
    CHECK(row.comment == QLatin1String("// Row is a type alias for the stored bytes."));
}

// A func-body local never becomes a definition.
void testLocal(const QString &root)
{
    const QStringList store = goLines(root, "store.go");
    const LangDef strict = hitIn(root, "store.go", store, "strict bool) ([]Item, error) {", "strict");
    CHECK(!strict.found());
}

// A comment sharing the def's line never hides the def.
void testBlockSameLine(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef touch = hitIn(root, "app.go", app, "_ = touch()", "touch");
    CHECK(touch.found());
    CHECK(touch.signature.contains(QLatin1String("func touch() {}")));
}

// Code after a block's mid-line close scans clean, and comment text never indexes.
void testBlockMidLine(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef part = hitIn(root, "app.go", app, "_ = part()", "part");
    CHECK(part.found());
    CHECK(part.signature.contains(QLatin1String("func part() {}")));
    const LangDef spans = hitIn(root, "app.go", app, "/* spans", "spans");
    CHECK(!spans.found());
}

// A comment opening after code never lets its lines index a phantom def.
void testBlockAfterCode(const QString &root)
{
    const QStringList app = goLines(root, "app.go");
    const LangDef phantom = hitIn(root, "app.go", app, "func phantom() {", "phantom");
    CHECK(!phantom.found());
    const LangDef end = hitIn(root, "app.go", app, "end */", "end");
    CHECK(!end.found());
}

// A continuation line of a multi-line interface member never indexes a
// phantom member of its own.
void testMemberCont(const QString &root)
{
    const QStringList store = goLines(root, "store.go");
    const LangDef strict = hitIn(root, "store.go", store, "strict bool) ([]Item, error)", "strict");
    CHECK(!strict.found());
    const QStringList app = goLines(root, "app.go");
    const LangDef load = hitIn(root, "app.go", app, "loader.Load(1)", "Load");
    CHECK(load.found());
    CHECK(load.signature.contains(QLatin1String("Load(page int,")));
}

// A def-shaped line inside a raw string or a comment never indexes.
void testGhost(const QString &root)
{
    const QStringList store = goLines(root, "store.go");
    const int note = lineOf(store, QStringLiteral("func ghost() {"));
    CHECK(note > 0);
    const LangDef ghost = hitIn(root, "store.go", store, "func ghost() {", "ghost");
    CHECK(!ghost.found());
    const QStringList app = goLines(root, "app.go");
    const LangDef rawGhost = hitIn(root, "app.go", app, "\tfunc ghost() {", "ghost");
    CHECK(!rawGhost.found());
}

// Hovering the def opens a use.
void testDefUse(const QString &root)
{
    const QStringList store = goLines(root, "store.go");
    const int line = lineOf(store, QStringLiteral("func (s *Store) Save(item Item) error {"));
    const LangDef use = lookupUse(spotAt(root, "store.go", line,
                                         colOf(store.at(line - 1), QStringLiteral("Save")), "Save"));
    CHECK(use.found());
    CHECK(use.path != QLatin1String("store.go") || use.line != line);
    // The use popup shows the referenced line, not an empty pane.
    CHECK(use.signature.contains(QLatin1String("s.Save")));
}

void runGoDefs(const QString &root)
{
    testInterface(root);
    testStruct(root);
    testFunc(root);
    testMethod(root);
    testConst(root);
    testGroup(root);
    testBlockSameLine(root);
    testBlockMidLine(root);
    testBlockAfterCode(root);
    testMemberCont(root);
    testField(root);
    testAlias(root);
}

void runGoScopes(const QString &root)
{
    testLocal(root);
    testGhost(root);
    testDefUse(root);
}

} // namespace

int goNavTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    CHECK(seedRepo(dir.path()));
    forgetLang();
    warmLang(dir.path());
    runGoDefs(dir.path());
    runGoScopes(dir.path());
    forgetLang();
    return g_fails;
}
