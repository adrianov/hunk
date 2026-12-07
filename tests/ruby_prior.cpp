// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"
#include "LangDef.hpp"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QProcess>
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

bool git(const QString &root, const QStringList &args)
{
    QProcess process;
    process.setProgram(QStringLiteral("git"));
    process.setArguments(QStringList{QStringLiteral("-C"), root} + args);
    process.start();
    return process.waitForFinished(20000) && process.exitCode() == 0;
}

bool writeZip(const QString &root, const char *text)
{
    QFile file(QDir(root).filePath(QStringLiteral("zip.rb")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(text) >= 0;
}

bool gitUser(const QString &root)
{
    return git(root, {QStringLiteral("init")})
        && git(root, {QStringLiteral("config"), QStringLiteral("user.email"), QStringLiteral("t@example.com")})
        && git(root, {QStringLiteral("config"), QStringLiteral("user.name"), QStringLiteral("Test")});
}

bool commitZip(const QString &root)
{
    return writeZip(root, "class Zip\n  # Packs the main photo\n  def put_main_image_to_zip\n    zip\n  end\nend\n")
        && git(root, {QStringLiteral("add"), QStringLiteral("zip.rb")})
        && git(root, {QStringLiteral("commit"), QStringLiteral("-m"), QStringLiteral("add")});
}

LangDef lookupName(const QString &root, const char *name)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("zip.rb");
    spot.name = QLatin1String(name);
    return lookupDef(spot);
}

void checkRemoved(const LangDef &def)
{
    CHECK(def.prior && def.line == 3 && def.path == QLatin1String("zip.rb"));
    CHECK(def.signature.contains(QLatin1String("def put_main_image_to_zip")));
    CHECK(def.comment.contains(QLatin1String("Packs")) && def.body.contains(QLatin1String("zip")));
}

void armPrior(const QString &root)
{
    warmLang(root);
    langBase(QStringLiteral("HEAD"));
    forgetLang();
}

void testPriorGone()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    CHECK(dir.isValid() && gitUser(root) && commitZip(root));
    CHECK(writeZip(root, "class Zip\n  def put_images_to_zip\n    zip\n  end\nend\n"));
    armPrior(root);
    checkRemoved(lookupName(root, "put_main_image_to_zip"));
    const LangDef kept = lookupName(root, "put_images_to_zip");
    CHECK(kept.found() && !kept.prior && kept.line == 2);
    langBase({});
    forgetLang();
}

void testPriorRow()
{
    FileDiff file;
    file.oldPath = file.newPath = QStringLiteral("zip.rb");
    DiffRow gone;
    gone.leftNum = 3;
    DiffRow now;
    now.rightNum = 3;
    file.rows = {gone, now};
    bool oldSide = false;
    CHECK(rowForLine(file, 3, &oldSide, true) == 0 && oldSide);
    CHECK(rowForLine(file, 3, &oldSide) == 1 && !oldSide);
}

} // namespace

int rubyTests();
int rubyLocalTests();

int rubyPriorTests()
{
    testPriorGone();
    testPriorRow();
    return g_fails;
}

int rubyAndPriorTests()
{
    return rubyTests() + rubyPriorTests() + rubyLocalTests();
}
