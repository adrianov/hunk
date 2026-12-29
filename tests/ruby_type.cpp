// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"
#include "LangTune.hpp"
#include "RubyDetail.hpp"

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
    return file.write(QLatin1String(text).toUtf8()) >= 0;
}

const char *kCall = "    parent.store_qty!";

LangSpot legSpot(const QString &root, const char *path, int line)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.column = QLatin1String(kCall).indexOf(QLatin1String("store_qty!"));
    spot.name = QStringLiteral("store_qty!");
    spot.receiver = QStringLiteral("parent");
    return spot;
}

bool legHit(const LangDef &def)
{
    return def.path.endsWith(QLatin1String("host.rb"))
        && def.signature.contains(QLatin1String("def store_qty!"));
}

bool legOpen(const QString &root, const char *path, int line)
{
    LangSpot spot = legSpot(root, path, line);
    spot.receiver = rubyTyped(spot, QLatin1String(kCall));
    return spot.receiver == QLatin1String("Host") && legHit(lookupDef(spot));
}

bool legShut(const QString &root, const char *path, int line)
{
    LangSpot spot = legSpot(root, path, line);
    return rubyTyped(spot, QLatin1String(kCall)).isEmpty() && !lookupDef(spot).found();
}

void legModels(const QString &root)
{
    CHECK(putFile(root, "app/models/host.rb", "class Host\n  def store_qty!\n    1\n  end\nend\n"));
    CHECK(putFile(root, "app/models/other.rb", "class Other\n  def store_qty!\n    2\n  end\nend\n"));
}

void testAssoc()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    legModels(root);
    CHECK(putFile(root, "app/models/order_note.rb",
                  "class OrderNote\n  belongs_to :parent_host, class_name: \"Host\"\nend\n"));
    CHECK(putFile(root, "app/execute.rb",
                  "class Execute\n  def sync(order_note)\n    parent = order_note.parent_host\n"
                  "    parent.store_qty!\n  end\nend\n"));
    warmLang(root);
    CHECK(legOpen(root, "app/execute.rb", 4));
}

void testSafe()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    legModels(root);
    CHECK(putFile(root, "app/models/order_note.rb",
                  "class OrderNote\n  belongs_to :parent_host, class_name: \"Host\"\nend\n"));
    CHECK(putFile(root, "app/safe.rb",
                  "class Execute\n  def sync(order_note)\n    parent = order_note&.parent_host\n"
                  "    parent.store_qty!\n  end\nend\n"));
    warmLang(root);
    CHECK(legOpen(root, "app/safe.rb", 4));
}

void testDirect()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    legModels(root);
    CHECK(putFile(root, "app/direct.rb",
                  "class Execute\n  def sync\n    parent = Host.find_by(id: 1)\n"
                  "    parent.store_qty!\n  end\nend\n"));
    warmLang(root);
    CHECK(legOpen(root, "app/direct.rb", 4));
}

void testOr()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    legModels(root);
    CHECK(putFile(root, "app/or.rb",
                  "class Execute\n  def sync\n    parent ||= Host.find_by(id: 1)\n"
                  "    parent.store_qty!\n  end\nend\n"));
    CHECK(putFile(root, "app/eq.rb",
                  "class Execute\n  def sync\n    parent == Host.find_by(id: 1)\n"
                  "    parent.store_qty!\n  end\nend\n"));
    warmLang(root);
    CHECK(legOpen(root, "app/or.rb", 4) && legShut(root, "app/eq.rb", 4));
}

void testMiss()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    legModels(root);
    CHECK(putFile(root, "app/miss.rb",
                  "class Execute\n  def sync(order_note)\n    parent = order_note.missing\n"
                  "    parent.store_qty!\n  end\nend\n"));
    warmLang(root);
    CHECK(legShut(root, "app/miss.rb", 4) && legShut(root, "app/miss.rb", 40));
}

void testBody()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    legModels(root);
    CHECK(putFile(root, "app/models/order_note.rb",
                  "class OrderNote\n  def parent_host\n"
                  "    @parent_host ||= Host.find_by(id: host_id)\n  end\nend\n"));
    CHECK(putFile(root, "app/execute.rb",
                  "class Execute\n  def sync(order_note)\n    parent = order_note.parent_host\n"
                  "    parent.store_qty!\n  end\nend\n"));
    warmLang(root);
    CHECK(legOpen(root, "app/execute.rb", 4));
}

} // namespace

int rubyPrecTests();
int rubyScopeTests();

int rubyTypeTests()
{
    testAssoc();
    testSafe();
    testDirect();
    testOr();
    testMiss();
    testBody();
    return g_fails + rubyPrecTests() + rubyScopeTests();
}
