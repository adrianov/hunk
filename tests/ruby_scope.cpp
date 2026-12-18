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

bool putFile(const QString &root, const char *rel, const char *text)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(QLatin1String(text).toUtf8()) >= 0;
}

const char *kScope = "    scope.public_find(1)";

// A has_many, a scope with decoys of the same names, and a local assigned from that chain.
const char *kFiles[][2] = {
    {"app/models/member.rb", "class Member\n  has_many :exchanger_triggers\nend\n"},
    {"app/models/exchanger_trigger.rb", "class ExchangerTrigger\n  scope :active, -> { where(state: 1) }\n"
                                        "  class << self\n    def public_find(id)\n      find_by(id:)\n    end\n  end\nend\n"},
    {"app/models/order.rb",
     "class Order\n  scope :active, -> { where(state: 1) }\n  def self.public_find(id)\n    id\n  end\nend\n"},
    {"app/save.rb", "class Save\n  def active\n    @active ||= 1\n  end\nend\n"},
    {"app/endpoint.rb", "class Endpoint\n  def find\n    scope = current_user.exchanger_triggers.active\n"
                        "    scope.public_find(1)\n  end\nend\n"},
};

bool scopeOpen(const QString &root)
{
    LangSpot spot = defSpot(root, QStringLiteral("app/endpoint.rb"), 4,
                            QLatin1String(kScope).indexOf(QLatin1String("public_find")), QStringLiteral("public_find"),
                            QStringLiteral("scope"));
    spot.receiver = rubyTyped(spot, QLatin1String(kScope));
    return spot.receiver == QLatin1String("ExchangerTrigger")
        && lookupDef(spot).path == QLatin1String("app/models/exchanger_trigger.rb");
}

const char *kProcFiles[][2] = {
    {"app/models/user.rb", "class User\n  has_many :orders\nend\n"},
    {"app/models/shop.rb", "class Shop\n  has_many :orders\nend\n"},
    {"app/models/order.rb", "class Order\n  def number\n    id\n  end\nend\n"},
    {"app/models/other.rb", "class Other\n  def number\n    0\n  end\nend\n"},
    {"app/models/concerns/status.rb",
     "module Status\n  included do\n    scope :not_carts, -> { where(state: 1) }\n  end\nend\n"},
    {"app/list.rb", "class List\n  def call\n"
                    "    nums = user.orders.not_carts.order(created_at: :desc).limit(limit).map(&:number)\n"
                    "    orders = user.orders.not_carts\n"
                    "    orders.map(&:number)\n"
                    "  end\n  def limit\n    10\n  end\nend\n"},
    {"db/schema.rb", "create_table \"orders\" do |t|\n  t.string \"number\"\nend\n"},
};

const char *kChain = "    nums = user.orders.not_carts.order(created_at: :desc).limit(limit).map(&:number)";
const char *kLocal = "    orders.map(&:number)";

bool procHit(const QString &root, const char *path, int line, const char *text)
{
    const QString row = QLatin1String(text);
    const int column = row.indexOf(QLatin1String("&:number")) + 2;
    LangSpot spot = defSpot(root, QLatin1String(path), line, column, QStringLiteral("number"));
    spot.receiver = rubyTyped(spot, row);
    const LangDef def = lookupDef(spot);
    return spot.receiver == QLatin1String("Order") && def.path == QLatin1String("app/models/order.rb")
        && def.signature.contains(QLatin1String("def number"));
}

bool descQuiet(const QString &root)
{
    const QString row = QLatin1String(kChain);
    LangSpot spot = defSpot(root, QStringLiteral("app/list.rb"), 3, row.indexOf(QLatin1String(":desc")),
                            QStringLiteral("desc"));
    return rubyTyped(spot, row).isEmpty();
}

void testProc()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    for (const auto &file : kProcFiles)
        CHECK(putFile(dir.path(), file[0], file[1]));
    warmLang(dir.path());
    CHECK(procHit(dir.path(), "app/list.rb", 3, kChain));
    CHECK(procHit(dir.path(), "app/list.rb", 5, kLocal));
    CHECK(descQuiet(dir.path()));
}

const char *kConcern[][2] = {
    {"app/models/user.rb", "class User\n  has_many :orders\nend\n"},
    {"app/models/order.rb", "class Order\n  include Status\nend\n"},
    {"app/models/concerns/status.rb",
     "module Status\n  included do\n    scope :not_carts, -> { where(state: 1) }\n  end\nend\n"},
    {"app/models/concerns/other.rb",
     "module Other\n  included do\n    scope :not_carts, -> { none }\n  end\nend\n"},
    {"app/list.rb", "class List\n  def call\n    user.orders.not_carts\n  end\nend\n"},
};

bool concernOpen(const QString &root)
{
    const QString line = QStringLiteral("    user.orders.not_carts");
    const int column = line.indexOf(QLatin1String("not_carts"));
    LangSpot spot = defSpot(root, QStringLiteral("app/list.rb"), 3, column, QStringLiteral("not_carts"),
                            QStringLiteral("orders"));
    spot.receiver = rubyTyped(spot, line);
    const LangDef def = lookupDef(spot);
    return spot.receiver == QLatin1String("Order") && def.path == QLatin1String("app/models/concerns/status.rb")
        && def.signature.contains(QLatin1String("scope :not_carts"));
}

void testConcern()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    for (const auto &file : kConcern)
        CHECK(putFile(dir.path(), file[0], file[1]));
    warmLang(dir.path());
    CHECK(concernOpen(dir.path()));
}

} // namespace

int rubyScopeTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    for (const auto &file : kFiles)
        CHECK(putFile(dir.path(), file[0], file[1]));
    warmLang(dir.path());
    CHECK(scopeOpen(dir.path()));
    testProc();
    testConcern();
    return g_fails;
}
