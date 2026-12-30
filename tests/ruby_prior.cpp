// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"
#include "LangDef.hpp"
#include "LangTune.hpp"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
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
    return writeZip(root, "class Zip\n  # Packs the file\n  def pack_file\n    zip\n  end\nend\n")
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
    CHECK(def.signature.contains(QLatin1String("def pack_file")));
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
    CHECK(writeZip(root, "class Zip\n  def pack_files\n    zip\n  end\nend\n"));
    armPrior(root);
    checkRemoved(lookupName(root, "pack_file"));
    const LangDef kept = lookupName(root, "pack_files");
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

bool seedMovedUse(const QString &root)
{
    return gitUser(root)
        && writeZip(root, "class Zip\n  def call\n    notify\n  end\n  def notify\n  end\nend\n")
        && git(root, {QStringLiteral("add"), QStringLiteral("zip.rb")})
        && git(root, {QStringLiteral("commit"), QStringLiteral("-m"), QStringLiteral("add")})
        && writeZip(root, "class Zip\n  def call\n  end\n  def send_now\n    notify\n  end\n  def notify\n  end\nend\n");
}

void checkOldCall(const QString &root)
{
    const LangDef def = lookupDef(defSpot(root, QStringLiteral("zip.rb"), 3, 4, QStringLiteral("notify"), {}, false, true));
    CHECK(def.line == 5 && def.old && !def.prior);
}

void checkOldUse(const QString &root)
{
    const LangDef use = lookupUse(defSpot(root, QStringLiteral("zip.rb"), 5, 6, QStringLiteral("notify"), {}, true, true));
    CHECK(use.line == 3 && use.old && !use.prior);
}

void checkNewUse(const QString &root)
{
    const LangDef use = lookupUse(defSpot(root, QStringLiteral("zip.rb"), 7, 6, QStringLiteral("notify"), {}, true));
    CHECK(use.line == 5 && !use.old);
}

void testPriorUse()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    CHECK(dir.isValid() && seedMovedUse(root));
    armPrior(root);
    langEnsure(root, QStringLiteral("notify"));
    langEnsureOld(root, QStringLiteral("notify"));
    checkOldCall(root);
    checkOldUse(root);
    checkNewUse(root);
    langBase({});
    forgetLang();
}

bool writeHold(const QString &root, const char *text)
{
    QFile file(QDir(root).filePath(QStringLiteral("hold.rb")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(text) >= 0;
}

bool seedReaderUse(const QString &root)
{
    return gitUser(root)
        && writeHold(root, "class Hold\n  def initialize\n    @token = 1\n  end\n  def call\n    token\n  end\n"
                           "  attr_reader :token\nend\n")
        && git(root, {QStringLiteral("add"), QStringLiteral("hold.rb")})
        && git(root, {QStringLiteral("commit"), QStringLiteral("-m"), QStringLiteral("add")})
        && writeHold(root, "class Hold\n  def initialize\n    @token = 1\n    other\n  end\n  def call\n    token\n  end\n"
                           "  attr_reader :token\nend\n");
}

void checkOldReader(const QString &root)
{
    const LangDef old =
        lookupDef(defSpot(root, QStringLiteral("hold.rb"), 6, 4, QStringLiteral("token"), {}, false, true));
    CHECK(old.line == 3 && old.signature.contains(QLatin1String("@token =")) && old.old && !old.prior);
}

void checkNowReader(const QString &root)
{
    const LangDef now = lookupDef(defSpot(root, QStringLiteral("hold.rb"), 7, 4, QStringLiteral("token")));
    CHECK(now.line == 3 && now.signature.contains(QLatin1String("@token =")) && !now.old);
}

void testPriorReader()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    CHECK(dir.isValid() && seedReaderUse(root));
    armPrior(root);
    langEnsure(root, QStringLiteral("token"));
    langEnsureOld(root, QStringLiteral("token"));
    checkOldReader(root);
    checkNowReader(root);
    langBase({});
    forgetLang();
}

bool putAt(const QString &root, const char *rel, const char *text)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(text) >= 0;
}

LangDef lookupAt(const QString &root, const char *path, const char *name, const char *receiver = "")
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.name = QLatin1String(name);
    spot.receiver = QLatin1String(receiver);
    return lookupDef(spot);
}

bool startRepo(const QTemporaryDir &dir)
{
    return dir.isValid() && gitUser(dir.path());
}

bool commitAll(const QString &root)
{
    return git(root, {QStringLiteral("add"), QStringLiteral(".")})
        && git(root, {QStringLiteral("commit"), QStringLiteral("-m"), QStringLiteral("add")});
}

void checkAt(const LangDef &def, const char *path, int line)
{
    CHECK(def.path == QLatin1String(path) && def.line == line);
}

void testGrepClass()
{
    QTemporaryDir dir;
    CHECK(startRepo(dir) && putAt(dir.path(), "app/admin/widgets/panel_widgets.rb", "Admin.register Widgets::PanelWidget\n")
          && putAt(dir.path(), "app/models/widgets/panel_widget.rb", "class Widgets::PanelWidget\nend\n")
          && commitAll(dir.path()));
    warmLang(dir.path());
    checkAt(lookupAt(dir.path(), "app/admin/widgets/panel_widgets.rb", "Widgets::PanelWidget"),
            "app/models/widgets/panel_widget.rb", 1);
    forgetLang();
}

void testGrepNested()
{
    QTemporaryDir dir;
    CHECK(startRepo(dir) && putAt(dir.path(), "app/use.rb", "Widgets::PanelWidget.new\n")
          && putAt(dir.path(), "app/models/widgets/panel_widget.rb", "module Widgets\n  class PanelWidget\n  end\nend\n")
          && commitAll(dir.path()));
    warmLang(dir.path());
    checkAt(lookupAt(dir.path(), "app/use.rb", "Widgets::PanelWidget"), "app/models/widgets/panel_widget.rb", 2);
    forgetLang();
}

bool seedUntracked(const QString &root)
{
    return putAt(root, "keep.rb", "class Keep\nend\n") && commitAll(root)
        && putAt(root, "app/models/fresh.rb", "class Fresh\n  def ping\n  end\nend\n")
        && putAt(root, "app/use.rb", "Fresh.new.ping\n");
}

void testGrepUntracked()
{
    QTemporaryDir dir;
    CHECK(startRepo(dir) && seedUntracked(dir.path()));
    warmLang(dir.path());
    checkAt(lookupAt(dir.path(), "app/use.rb", "Fresh"), "app/models/fresh.rb", 1);
    checkAt(lookupAt(dir.path(), "app/use.rb", "ping"), "app/models/fresh.rb", 2);
    forgetLang();
}

void testGrepPack()
{
    QTemporaryDir dir;
    CHECK(startRepo(dir) && putAt(dir.path(), "app/use.rb", "Widgets::PanelWidget.new\n")
          && putAt(dir.path(), "packs/widgets/app/models/widgets/panel_widget.rb", "class Widgets::PanelWidget\nend\n")
          && commitAll(dir.path()));
    warmLang(dir.path());
    checkAt(lookupAt(dir.path(), "app/use.rb", "Widgets::PanelWidget"),
            "packs/widgets/app/models/widgets/panel_widget.rb", 1);
    forgetLang();
}

bool seedDefine(const QString &root)
{
    return putAt(root, "app/models/order.rb", "class Order\n  include Certs\nend\n")
        && putAt(root, "app/models/concerns/certs.rb",
                 "module Certs\n  NAMES = %w[cards].freeze\n  included do\n"
                 "    NAMES.each do |item|\n      define_method(\"add_#{item.singularize}\") do\n"
                 "        1\n      end\n    end\n  end\nend\n")
        && putAt(root, "app/use.rb", "Order.new.add_card\n") && commitAll(root);
}

void checkDefine(const QString &root)
{
    const LangDef def = lookupAt(root, "app/use.rb", "add_card", "Order");
    CHECK(def.path == QLatin1String("app/models/concerns/certs.rb")
          && def.signature.contains(QLatin1String("define_method")));
}

void testGrepDefine()
{
    QTemporaryDir dir;
    CHECK(startRepo(dir) && seedDefine(dir.path()));
    warmLang(dir.path());
    checkDefine(dir.path());
    forgetLang();
}

} // namespace

int rubyTests();
int rubyLocalTests();
int rubyBlockLocalTests();

int rubyPriorTests()
{
    testPriorGone();
    testPriorRow();
    testPriorUse();
    testPriorReader();
    testGrepClass();
    testGrepNested();
    testGrepUntracked();
    testGrepPack();
    testGrepDefine();
    return g_fails;
}

int rubyAndPriorTests()
{
    return rubyTests() + rubyPriorTests() + rubyLocalTests() + rubyBlockLocalTests();
}
