// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"
#include "LangTune.hpp"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QThreadPool>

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

bool writeAt(const QString &path, const QString &text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(text.toUtf8()) >= 0;
}

LangDef lookupName(const QString &root, const QString &path, const QString &name)
{
    LangSpot spot;
    spot.root = root;
    spot.path = path;
    spot.name = name;
    return lookupDef(spot);
}

void testRubyBody(const QString &root)
{
    const LangDef def = lookupName(root, QStringLiteral("app.rb"), QStringLiteral("counter"));
    CHECK(def.path == QLatin1String("app.rb") && def.line == 5
          && def.comment.contains(QLatin1String("Counts widgets")));
    CHECK(def.signature == QLatin1String("def counter(start)"));
}

void testRubyTail(const QString &root)
{
    const LangDef def = lookupName(root, QStringLiteral("app.rb"), QStringLiteral("counter"));
    CHECK(def.body.contains(QLatin1String("start + 1")) && def.body.trimmed().endsWith(QLatin1String("end")));
}

void testRubySelf(const QString &root)
{
    const LangDef def = lookupName(root, QStringLiteral("app.rb"), QStringLiteral("build"));
    CHECK(def.line == 9);
    CHECK(def.signature.contains(QLatin1String("def self.build")));
    CHECK(def.body.contains(QLatin1String("if ready")));
    CHECK(def.body.trimmed().endsWith(QLatin1String("end")));
}

void testRubyOther(const QString &root)
{
    const LangDef def = lookupName(root, QStringLiteral("call.rb"), QStringLiteral("counter"));
    CHECK(def.path == QLatin1String("app.rb") && def.line == 5);
}

void testRubyHere(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app.rb");
    spot.name = QStringLiteral("counter");
    spot.line = 5;
    CHECK(!lookupDef(spot).found());
    spot.line = 6;
    CHECK(lookupDef(spot).line == 5);
}

void testRubyMiss(const QString &root)
{
    CHECK(!lookupName(root, QStringLiteral("app.rb"), QStringLiteral("missing")).found());
    const LangDef cpp = lookupName(root, QStringLiteral("app.cpp"), QStringLiteral("counter"));
    CHECK(cpp.path == QLatin1String("app.cpp") && cpp.signature.contains(QLatin1String("void counter")));
}

LangSpot greetSpot(const QString &root, int line, bool onDef)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app.rb");
    spot.name = QStringLiteral("greet");
    spot.line = line;
    spot.onDef = onDef;
    return spot;
}

void startFast(const QString &root)
{
    langAsync(QCoreApplication::instance());
    forgetLang();
    warmLang(root);
}

void stopFast()
{
    QThreadPool::globalInstance()->waitForDone();
    langAsync(nullptr);
    forgetLang();
}

void testFastHere()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    writeAt(QDir(root).filePath(QStringLiteral("app.rb")), QStringLiteral("def greet\n  1\nend\ngreet\n"));
    startFast(root);
    CHECK(lookupDef(greetSpot(root, 4, false)).line == 1);
    CHECK(lookupUse(greetSpot(root, 1, true)).line == 4);
    stopFast();
}

void testMemoize()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    writeAt(QDir(root).filePath("build.rb"),
            "class Build\nuse def things\nmemoize def order\n"
            "current_user.orders.find(params[:order_id])\nend\ndef checkout\n"
            "build(order:, version: current)\nend\n");
    warmLang(root);
    LangSpot spot;
    spot.root = root;
    spot.path = "build.rb";
    spot.line = 7;
    spot.name = langTune(Lang::Ruby)->name(QStringLiteral("build(order:)"), 6, 11, SynKind::Variable);
    const LangDef def = lookupDef(spot);
    CHECK(def.line == 3 && def.body.contains("current_user") && !lookupName(root, "build.rb", "things").found());
}

} // namespace

int rubyPickTests();
int rubyForwardTests();
int rubyUseTests();

QString sampleRuby()
{
    return QStringLiteral("def other\n"
                          "end\n"
                          "\n"
                          "# Counts widgets\n"
                          "def counter(start)\n"
                          "  start + 1\n"
                          "end\n"
                          "\n"
                          "def self.build\n"
                          "  if ready\n"
                          "    1\n"
                          "  end\n"
                          "  2\n"
                          "end\n");
}

void writeSample(const QString &root)
{
    writeAt(QDir(root).filePath(QStringLiteral("app.rb")), sampleRuby());
    writeAt(QDir(root).filePath(QStringLiteral("call.rb")), QStringLiteral("counter\n"));
    writeAt(QDir(root).filePath(QStringLiteral("app.cpp")), QStringLiteral("void counter() {}\n"));
}

void rubySample(const QString &root)
{
    warmLang(root);
    testRubyBody(root);
    testRubyTail(root);
    testRubySelf(root);
    testRubyOther(root);
    testRubyHere(root);
    testRubyMiss(root);
}

int rubyTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    writeSample(dir.path());
    rubySample(dir.path());
    testFastHere();
    testMemoize();
    return g_fails + rubyPickTests() + rubyForwardTests() + rubyUseTests();
}
