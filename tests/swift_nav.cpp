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

QStringList appLines(const QString &root)
{
    QFile file(QDir(root).filePath(QStringLiteral("Sources/App.swift")));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
}

LangDef hitAt(const QString &root, const QStringList &lines, const char *needle, const char *name)
{
    const int line = lineOf(lines, QLatin1String(needle));
    const int column = colOf(lines.at(line - 1), QLatin1String(name));
    return lookupDef(spotAt(root, "Sources/App.swift", line, column, name));
}

bool seedRepo(const QString &root)
{
    return putFile(root, "Sources/App.swift",
                   "import Foundation\n"
                   "\n"
                   "/// Loads a session from disk.\n"
                   "final class Session {\n"
                   "    let store: Store\n"
                   "    var title = \"Untitled\"\n"
                   "    init(store: Store) {\n"
                   "        self.store = store\n"
                   "    }\n"
                   "\n"
                   "    /// Reads the saved session.\n"
                   "    func load() {\n"
                   "        store.open()\n"
                   "    }\n"
                   "\n"
                   "    func amount() -> Int {\n"
                   "        let extra = 2\n"
                   "        return limit + extra\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "struct Store {\n"
                   "    func open() {\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "enum Tone {\n"
                   "    case low\n"
                   "    case high\n"
                   "}\n"
                   "\n"
                   "protocol Painter {\n"
                   "    func draw()\n"
                   "}\n"
                   "\n"
                   "let limit = 3\n")
        && putFile(root, "Sources/Use.swift",
                   "let session = Session(store: Store())\n"
                   "session.load()\n"
                   "_ = limit\n");
}

void testType(const QString &root)
{
    const LangDef store = lookupDef(spotAt(root, "Sources/Use.swift", 1, colOf("let session = Session(store: Store())",
                                                                                QStringLiteral("Store")), "Store"));
    CHECK(store.path == QLatin1String("Sources/App.swift"));
    CHECK(store.signature.startsWith(QLatin1String("struct Store")));
}

void testFunc(const QString &root)
{
    const QStringList lines = appLines(root);
    const LangDef open = hitAt(root, lines, "store.open()", "open");
    CHECK(open.path == QLatin1String("Sources/App.swift"));
    CHECK(open.owner == QLatin1String("Store"));
    CHECK(open.signature.contains(QLatin1String("func open")));
}

void testProperty(const QString &root)
{
    const QStringList lines = appLines(root);
    const LangDef store = hitAt(root, lines, "self.store = store", "store");
    CHECK(store.path == QLatin1String("Sources/App.swift"));
    CHECK(store.signature.startsWith(QLatin1String("let store")));
    CHECK(store.owner == QLatin1String("Session"));
}

void testLocal(const QString &root)
{
    const QStringList lines = appLines(root);
    const LangDef extra = hitAt(root, lines, "return limit + extra", "extra");
    CHECK(!extra.found());
}

void testGlobal(const QString &root)
{
    const LangDef limit = lookupDef(spotAt(root, "Sources/Use.swift", 3, colOf("_ = limit", QStringLiteral("limit")),
                                           "limit"));
    CHECK(limit.path == QLatin1String("Sources/App.swift"));
    CHECK(limit.signature.startsWith(QLatin1String("let limit")));
}

void testComment(const QString &root)
{
    const QStringList lines = appLines(root);
    const int defLine = lineOf(lines, QStringLiteral("func load()"));
    const LangDef load = lookupDef(spotAt(root, "Sources/Use.swift", 2,
                                          colOf("session.load()", QStringLiteral("load")), "load"));
    CHECK(load.path == QLatin1String("Sources/App.swift"));
    CHECK(load.line == defLine);
    CHECK(load.comment == QLatin1String("Reads the saved session."));
}

void testDefUse(const QString &root)
{
    const QStringList lines = appLines(root);
    const int line = lineOf(lines, QStringLiteral("struct Store"));
    const LangDef use = lookupUse(spotAt(root, "Sources/App.swift", line,
                                         colOf(lines.at(line - 1), QStringLiteral("Store")), "Store"));
    CHECK(use.found());
    CHECK(use.path != QLatin1String("Sources/App.swift") || use.line != line);
    // The use popup shows the referenced line, not an empty pane.
    CHECK(use.signature.contains(QLatin1String("Store")));
}

} // namespace

void runSwiftNames(const QString &root)
{
    testType(root);
    testGlobal(root);
    testComment(root);
}

void runSwiftScopes(const QString &root)
{
    testFunc(root);
    testProperty(root);
    testLocal(root);
    testDefUse(root);
}

int swiftNavTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    CHECK(seedRepo(dir.path()));
    forgetLang();
    warmLang(dir.path());
    runSwiftNames(dir.path());
    runSwiftScopes(dir.path());
    forgetLang();
    return g_fails;
}
