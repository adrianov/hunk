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

QStringList pyLines(const QString &root, const char *name)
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
    return putFile(root, "session.py",
                   "\"\"\"Session handling for the client.\"\"\"\n"
                   "\n"
                   "MAX_RETRIES = 3\n"
                   "\n"
                   "# Cookies the client accepts.\n"
                   "class Session:\n"
                   "    \"\"\"A client session with the server.\n"
                   "\n"
                   "    The session merges per-request options with the store.\n"
                   "\n"
                   "    def ghost():\n"
                   "        never indexed\n"
                   "    \"\"\"\n"
                   "\n"
                   "    timeout = 10\n"
                   "\n"
                   "    def __init__(self, store):\n"
                   "        self.store = store\n"
                   "\n"
                   "    # Loads rows through the store.\n"
                   "    def load(self, path,\n"
                   "             strict=False):\n"
                   "        \"\"\"Reads the saved session.\n"
                   "\n"
                   "        The load merges the store rows.\n"
                   "        \"\"\"\n"
                   "        pending = 2\n"
                   "        return self.store.open(path) + pending\n"
                   "\n"
                   "    # Merges the rows with tags.\n"
                   "    def merge(self, left,\n"
                   "              right):\n"
                   "        return left + right\n"
                   "\n"
                   "\n"
                   "def home():\n"
                   "    \"\"\"Builds the home page.\"\"\"\n"
                   "    return MAX_RETRIES\n")
        && putFile(root, "routes.py",
                   "@app.route(\"/\")\n"
                   "def index():\n"
                   "    \"\"\"Shows the home page.\"\"\"\n"
                   "    page = home()\n"
                   "    return page\n"
                   "\n"
                   "\n"
                   "def build(store):\n"
                   "    session = Session(store)\n"
                   "    session.load(\"/feed\", strict=True)\n"
                   "    limit = session.timeout\n"
                   "    shown = index()\n"
                   "    return shown\n")
        && putFile(root, "run.py",
                   "from routes import build\n"
                   "\n"
                   "build(store)\n");
}

void testType(const QString &root)
{
    const QStringList routes = pyLines(root, "routes.py");
    const LangDef def = hitIn(root, "routes.py", routes, "session = Session(store)", "Session");
    CHECK(def.path == QLatin1String("session.py"));
    CHECK(def.signature.startsWith(QLatin1String("class Session")));
    // The docstring shows as the comment; the "#" line above stays a fallback.
    CHECK(def.comment == QLatin1String("A client session with the server."));
}

void testFunc(const QString &root)
{
    const QStringList session = pyLines(root, "session.py");
    const QStringList routes = pyLines(root, "routes.py");
    const LangDef load = hitIn(root, "routes.py", routes, "session.load(", "load");
    CHECK(load.path == QLatin1String("session.py"));
    CHECK(load.owner == QLatin1String("Session"));
    // A signature that spans lines joins into one.
    CHECK(load.signature == QLatin1String("def load(self, path, strict=False):"));
    CHECK(load.comment == QLatin1String("Reads the saved session."));
    CHECK(load.line == lineOf(session, QStringLiteral("def load")));
}

// A multi-line def without a docstring reads the # comments above its def
// line, not the lines above its closing signature line.
void testHeadComment(const QString &root)
{
    const QStringList session = pyLines(root, "session.py");
    const LangDef merge = hitIn(root, "session.py", session, "left + right", "merge");
    CHECK(merge.comment == QLatin1String("Merges the rows with tags."));
}

void testGlobal(const QString &root)
{
    const QStringList session = pyLines(root, "session.py");
    const LangDef retries = hitIn(root, "session.py", session, "return MAX_RETRIES", "MAX_RETRIES");
    CHECK(retries.path == QLatin1String("session.py"));
    CHECK(retries.signature == QLatin1String("MAX_RETRIES = 3"));
    CHECK(retries.owner.isEmpty());
}

void testAttr(const QString &root)
{
    const QStringList routes = pyLines(root, "routes.py");
    const LangDef timeout = hitIn(root, "routes.py", routes, "session.timeout", "timeout");
    CHECK(timeout.path == QLatin1String("session.py"));
    CHECK(timeout.owner == QLatin1String("Session"));
    CHECK(timeout.signature == QLatin1String("timeout = 10"));
}

void testLocal(const QString &root)
{
    const QStringList session = pyLines(root, "session.py");
    const LangDef pending = hitIn(root, "session.py", session, "pending = 2", "pending");
    CHECK(!pending.found());
}

// A def inside a docstring is text, never a definition.
void testGhost(const QString &root)
{
    const QStringList session = pyLines(root, "session.py");
    const LangDef ghost = hitIn(root, "session.py", session, "def ghost():", "ghost");
    CHECK(!ghost.found());
}

void testDecorated(const QString &root)
{
    const QStringList routes = pyLines(root, "routes.py");
    const LangDef index = hitIn(root, "routes.py", routes, "shown = index()", "index");
    CHECK(index.path == QLatin1String("routes.py"));
    CHECK(index.signature.startsWith(QLatin1String("def index")));
    CHECK(index.comment == QLatin1String("Shows the home page."));
}

void testDefUse(const QString &root)
{
    const QStringList session = pyLines(root, "session.py");
    const int line = lineOf(session, QStringLiteral("class Session"));
    const LangDef use = lookupUse(spotAt(root, "session.py", line,
                                         colOf(session.at(line - 1), QStringLiteral("Session")), "Session"));
    CHECK(use.found());
    CHECK(use.path != QLatin1String("session.py") || use.line != line);
    // The use popup shows the referenced line, not an empty pane.
    CHECK(use.signature.contains(QLatin1String("Session")));
}

} // namespace

void runPyDefs(const QString &root)
{
    testType(root);
    testFunc(root);
    testHeadComment(root);
    testGlobal(root);
    testAttr(root);
}

void runPyScopes(const QString &root)
{
    testLocal(root);
    testGhost(root);
    testDecorated(root);
    testDefUse(root);
}

int pyNavTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    CHECK(seedRepo(dir.path()));
    forgetLang();
    warmLang(dir.path());
    runPyDefs(dir.path());
    runPyScopes(dir.path());
    forgetLang();
    return g_fails;
}
