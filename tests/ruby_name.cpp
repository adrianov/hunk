// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"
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

LangDef lookupAt(const QString &root, const char *path, int line, int column, const char *name)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.column = column;
    spot.name = QLatin1String(name);
    return lookupDef(spot);
}

LangDef lookupName(const QString &root, const char *path, const char *name)
{
    return lookupAt(root, path, 0, 0, name);
}

bool putFile(const QString &root, const char *rel, const char *text)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(QLatin1String(text).toUtf8()) >= 0;
}

void testRubyType()
{
    QString name;
    CHECK(rubyTypeName(QStringLiteral("class App::Metrics::Sync < App::Metrics::Base"), &name));
    CHECK(name == QLatin1String("App::Metrics::Sync"));
    CHECK(!rubyTypeName(QStringLiteral("class << self"), &name));
    CHECK(rubyConst(QStringLiteral("App::Metrics::Sync.duration"), 14, 18) == name);
}

void testAssign()
{
    QString name;
    CHECK(rubyAssign(QStringLiteral("DEFAULT_PAYMENT = 'card'"), &name));
    CHECK(name == QLatin1String("DEFAULT_PAYMENT") && !rubyAssign(QStringLiteral("DEFAULT_PAYMENT == 'card'"), &name));
    CHECK(rubyConst(QStringLiteral("private_constant :DEFAULT_PAYMENT"), 17, 33) == QLatin1String("DEFAULT_PAYMENT"));
}

bool arrayShown(const LangDef &def)
{
    return def.signature.contains(u"ho]st") && def.signature.contains(u":host") && def.signature.trimmed().endsWith(u"]")
        && !def.signature.contains(u"def labels") && def.body.isEmpty();
}

void testConstArray()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "tags.rb",
                  "TAG_LIST = [\n  :one,\n  :two,\n  :three,\n  :four,\n  :five,\n  :six,\n"
                  "  \"ho]st\",\n  :host,\n]\n\nFOR_SHOP = <<SQL.squish.freeze\n  JOIN shops\n  SQL\nSQL\n\ndef labels\nend\n"));
    warmLang(root);
    CHECK(arrayShown(lookupName(root, "use.rb", "TAG_LIST")));
    CHECK(lookupName(root, "use.rb", "FOR_SHOP").signature.endsWith(u"JOIN shops\n  SQL\nSQL"));
}

void testConstDef()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "pay.rb",
                  "module Shop\n  class Pay\n    # Card\n    DEFAULT_PAYMENT = 'card'\n"
                  "    private_constant :DEFAULT_PAYMENT\n  end\nend\n"));
    warmLang(root);
    const LangDef def = lookupName(root, "use.rb", "Pay::DEFAULT_PAYMENT");
    CHECK(def.path == QLatin1String("pay.rb") && def.line == 4 && def.signature.contains(QLatin1String("'card'"))
          && def.comment.contains(QLatin1String("Card")));
}

void testConstInterp()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "code.rb", "MASK = 'A'\nFORMAT = /\\A(#{MASK}).*\\z/\nNEXT = 1\n"));
    warmLang(root);
    const LangDef def = lookupName(root, "use.rb", "FORMAT");
    CHECK(def.line == 2 && def.signature.contains(QLatin1String("FORMAT")) && !def.signature.contains(QLatin1String("NEXT"))
          && def.body.isEmpty());
}

void testIncludeConst()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    CHECK(putFile(root, "status.rb", "module Status\n  DONE = 1\nend\n")
          && putFile(root, "order.rb", "class Order\n  include Status\nend\n")
          && putFile(root, "other.rb", "class Other\nend\n"));
    warmLang(root);
    CHECK(lookupName(root, "use.rb", "Order::DONE").line == 2
          && !lookupName(root, "use.rb", "Other::DONE").found());
}

bool userModel(const QString &root)
{
    const LangDef model = lookupName(root, "app/services/user/save_history.rb", "User");
    return model.path == QLatin1String("app/models/user.rb") && model.line == 2 && model.comment.contains(QLatin1String("Account"));
}

void testModel()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "app/models/user.rb", "# Account\nclass User < ApplicationRecord\n  MIN_AGE = 18\nend\n"));
    CHECK(putFile(root, "app/services/user/save_history.rb",
                  "class User\n  class SaveHistory\n    def self.call\n    end\n  end\nend\n"));
    warmLang(root);
    CHECK(userModel(root));
}

void testBareClass()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "app/services/notifier.rb", "class Notifier\n  def self.call\n  end\nend\n"));
    CHECK(putFile(root, "app/services/chat/alerts/notifier.rb",
                  "class Chat::Alerts::Notifier < Chat::Alerts::Base\nend\n"));
    CHECK(putFile(root, "app/services/orders/report.rb", "Notifier.call\n"));
    warmLang(root);
    const LangDef def = lookupName(root, "app/services/orders/report.rb", "Notifier");
    CHECK(def.path == QLatin1String("app/services/notifier.rb") && def.line == 1
          && def.signature.startsWith(QLatin1String("class Notifier")));
}

bool nestedClass(const QString &root)
{
    const LangDef def = lookupName(root, "karafka.rb", "App::KarafkaMonitor");
    return def.path == QLatin1String("lib/app/karafka_monitor.rb") && def.line == 3 && def.comment.isEmpty()
        && def.signature.startsWith(QLatin1String("module App\n  # monitor\n"))
        && def.signature.contains(QLatin1String("class KarafkaMonitor")) && def.body.contains(QLatin1String("1"))
        && def.body.endsWith(QLatin1String("\nend"));
}

void testNestedClass()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "karafka.rb", "config.monitor = App::KarafkaMonitor.new\n"));
    CHECK(putFile(root, "lib/app/karafka_monitor.rb",
                  "module App\n  # monitor\n  class KarafkaMonitor < Karafka::Instrumentation::Monitor\n    def instrument\n      1\n    end\n  end\nend\n"));
    warmLang(root);
    CHECK(nestedClass(root));
}

void testNestPath()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "lib/app/metrics/sync.rb",
                  "module App\n  module Metrics\n    class Sync\n      def self.call\n      end\n    end\n  end\nend\n"));
    CHECK(putFile(root, "call.rb", "module App\n  Metrics::Sync.call\nend\n"));
    warmLang(root);
    const LangDef nest = lookupName(root, "call.rb", "Metrics::Sync");
    CHECK(nest.path == QLatin1String("lib/app/metrics/sync.rb") && nest.line == 3
          && nest.signature.contains(QLatin1String("class Sync")));
}

void testCompactNest()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "app/services/http/client.rb",
                  "module Http\n"
                  "  class Client\n"
                  "    def initialize\n"
                  "      @fallback = Fallback.new(shop_id: 1)\n"
                  "    end\n"
                  "  end\n"
                  "end\n"));
    CHECK(putFile(root, "app/services/http/fallback.rb",
                  "class Http::Fallback\n"
                  "  def initialize(shop_id:, due_at:)\n"
                  "  end\n"
                  "end\n"));
    warmLang(root);
    const LangDef def = lookupName(root, "app/services/http/client.rb", "Fallback");
    CHECK(def.path == QLatin1String("app/services/http/fallback.rb") && def.line == 1
          && def.signature.contains(QLatin1String("class Http::Fallback")));
}

bool localNav(const QString &root)
{
    const LangDef local = lookupAt(root, "path_normalizer.rb", 8, 4, "normalized");
    const LangDef block = lookupAt(root, "recorder.rb", 6, 6, "normalized");
    const LangDef assign = lookupAt(root, "path_normalizer.rb", 6, 4, "normalized");
    const LangDef after = lookupAt(root, "recorder.rb", 8, 4, "normalized");
    return local.line == 6 && block.line == 3 && !assign.found()
        && after.path == QLatin1String("path_normalizer.rb") && after.line == 2;
}

void testLocal()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "path_normalizer.rb",
                  "class PathNormalizer\n  def normalized(prices)\n    prices\n  end\n  def call\n"
                  "    normalized = path.dup\n\n    normalized.gsub!(\"a\", \"b\")\n  end\nend\n"));
    CHECK(putFile(root, "recorder.rb",
                  "class Recorder\n  def normalize(attributes)\n"
                  "    attributes.each_with_object({}) do |(key, value), normalized|\n      next if value.nil?\n\n"
                  "      normalized[key]\n    end\n    normalized\n  end\nend\n"));
    warmLang(root);
    CHECK(localNav(root));
}

void quoteFiles(const QString &root)
{
    CHECK(putFile(root, "app/models/user.rb", "class User\nend\n"));
    CHECK(putFile(root, "app/models/order.rb", "class Order\n  has_many :cards, class_name: 'User'\nend\n"));
}

void quoteHit(const QString &root)
{
    const QString line = QStringLiteral("  has_many :cards, -> { valid }, class_name: 'User', dependent: :destroy");
    const int column = line.indexOf(QLatin1String("User"));
    CHECK(rubyClassQuote(line, column) == QLatin1String("User"));
    CHECK(lookupDef(defSpot(root, QStringLiteral("app/models/order.rb"), 2, column, QStringLiteral("User"))).path
          == QLatin1String("app/models/user.rb"));
}

void quoteOpen()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    quoteFiles(root);
    warmLang(root);
    quoteHit(root);
}

void quoteNested()
{
    const QString own = QStringLiteral("           class_name: \"Admin::User\",");
    CHECK(rubyClassQuote(own, own.indexOf(QLatin1String("Admin"))) == QLatin1String("Admin::User"));
    const QString lead = QStringLiteral("  has_many :cards, class_name: '::User'");
    CHECK(rubyClassQuote(lead, lead.indexOf(QLatin1String("User"))) == QLatin1String("User"));
}

void quoteQuiet()
{
    const QString line = QStringLiteral("  has_many :cards, -> { valid }, class_name: 'User'");
    CHECK(rubyClassQuote(line, line.indexOf(QLatin1String("valid"))).isEmpty());
    CHECK(rubyClassQuote(QStringLiteral("  my_class_name: 'User'"), 16).isEmpty());
}

void testClassQuote()
{
    quoteOpen();
    quoteNested();
    quoteQuiet();
}

void assocLine()
{
    const QString line = QStringLiteral("  belongs_to :user");
    CHECK(rubyAssocClass(line, line.indexOf(QLatin1String("user")), QStringLiteral("user")) == QLatin1String("User"));
    const QString named = QStringLiteral("  belongs_to :owner, class_name: 'User'");
    CHECK(rubyAssocClass(named, named.indexOf(QLatin1String("owner")), QStringLiteral("owner")) == QLatin1String("User"));
}

void assocThrough()
{
    const QString many = QStringLiteral("  has_many :orders, through: :user");
    CHECK(rubyAssocClass(many, many.indexOf(QLatin1String("orders")), QStringLiteral("orders")) == QLatin1String("Order"));
    CHECK(rubyAssocClass(many, many.lastIndexOf(QLatin1String("user")), QStringLiteral("user")).isEmpty());
}

void assocFiles(const QString &root)
{
    CHECK(putFile(root, "app/models/user.rb", "class User\nend\n"));
    CHECK(putFile(root, "app/models/review.rb", "class Review\n  belongs_to :user\nend\n"));
    CHECK(putFile(root, "db/schema.rb", "create_table \"query_stats\" do |t|\n  t.text \"user\"\nend\n"));
}

bool assocHit(const QString &root)
{
    const QString line = QStringLiteral("  belongs_to :user");
    const int column = line.indexOf(QLatin1String("user"));
    const LangDef opened = lookupDef(defSpot(root, QStringLiteral("app/models/review.rb"), 2, column,
                                            rubyAssocClass(line, column, QStringLiteral("user"))));
    return opened.path == QLatin1String("app/models/user.rb")
        && !lookupAt(root, "app/models/review.rb", 2, column, "user").found();
}

void assocOpen()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    assocFiles(root);
    warmLang(root);
    CHECK(assocHit(root));
}

void assocNext()
{
    const QString line = QStringLiteral("  has_many :events, -> { order(id: :desc) },");
    const QString sig = line + QStringLiteral("\n    class_name: 'OrderEvent',");
    const int column = line.indexOf(QLatin1String("events"));
    CHECK(rubyAssocClass(line, column, QStringLiteral("events"), sig) == QLatin1String("OrderEvent"));
}

void testAssoc()
{
    assocLine();
    assocThrough();
    assocOpen();
    assocNext();
}

void testRubyClass()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "lib/sync.rb",
                  "# frozen_string_literal: true\n\n# Stages\n"
                  "class App::Metrics::Sync < Base\n  histogram(:duration)\nend\n"));
    warmLang(root);
    const LangDef def = lookupName(root, "call.rb", "App::Metrics::Sync");
    CHECK(def.line == 4 && def.comment.contains(QLatin1String("Stages"))
          && def.body.contains(QLatin1String("histogram(:duration)")));
    CHECK(lookupName(root, "call.rb", "Metrics::Sync").line == 4);
}

} // namespace

int rubyRecvTests();
int rubyHashTests();

int moreRubyTests()
{
    return rubyHashTests() + rubyRecvTests();
}

int rubyNameTests()
{
    testRubyType();
    testAssign();
    testConstDef();
    testConstInterp();
    testIncludeConst();
    testConstArray();
    testModel();
    testBareClass();
    testNestedClass();
    testNestPath();
    testCompactNest();
    testLocal();
    testRubyClass();
    testClassQuote();
    testAssoc();
    return g_fails + moreRubyTests();
}
