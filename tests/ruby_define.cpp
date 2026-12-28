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
    return file.write(QLatin1String(text).toUtf8()) >= 0;
}

LangDef look(const QString &root, const char *name, const char *receiver)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app/use.rb");
    spot.name = QLatin1String(name);
    spot.receiver = QLatin1String(receiver);
    return lookupDef(spot);
}

void putDefine(const QString &root)
{
    CHECK(putFile(root, "app/models/order.rb", "class Order\n  include Certs\nend\n")
          && putFile(root, "app/models/concerns/certs.rb",
                     "module Certs\n  NAMES = %w[gift_cards vouchers].freeze\n"
                     "  included do\n    define_method(:plain_card) do\n      1\n    end\n"
                     "    NAMES.each do |item|\n      define_method(\"add_#{item.singularize}\") do\n"
                     "        2\n      end\n    end\n    %w[cards].each do |item|\n"
                     "      define_method(item) do\n        3\n      end\n    end\n  end\nend\n")
          && putFile(root, "app/use.rb", "order.add_gift_card\norder.plain_card\norder.cards\n"));
}

bool defineHit(const QString &root, const char *name, const char *receiver, const char *bit)
{
    const LangDef def = look(root, name, receiver);
    return def.path == QLatin1String("app/models/concerns/certs.rb") && def.signature.contains(QLatin1String(bit))
        && def.body.contains(QLatin1String("end"));
}

void putPred(const QString &root)
{
    CHECK(putFile(root, "app/models/flag.rb",
                  "class Flag\n  field :active, type: :boolean, default: false\n"
                  "  field :lit,\n    type: :boolean\n"
                  "  field :title, type: :string\n  has_many :orders\nend\n")
          && putFile(root, "app/models/hook.rb",
                     "class Hook\n  define_method(:ready?) { true }\n"
                     "  NAMES = %w[live].freeze\n  NAMES.each do |item|\n"
                     "    define_method(:\"#{item}?\") { true }\n  end\nend\n")
          && putFile(root, "app/models/both.rb",
                     "class Both\n  field :on, type: :boolean\n  def on?\n    true\n  end\nend\n")
          && putFile(root, "app/use.rb", "Flag.new.active?\nHook.new.ready?\nHook.new.live?\nBoth.new.on?\n"));
}

bool predHit(const QString &root, const char *name, const char *receiver, const char *path, const char *bit)
{
    const LangDef def = look(root, name, receiver);
    return def.path == QLatin1String(path) && def.signature.contains(QLatin1String(bit));
}

void testPred()
{
    QTemporaryDir pred;
    CHECK(pred.isValid());
    const QString root = pred.path();
    putPred(root);
    warmLang(root);
    const char *hits[][4] = {{"active?", "Flag", "app/models/flag.rb", "field :active"},
                             {"active?", "", "app/models/flag.rb", "field :active"},
                             {"lit?", "Flag", "app/models/flag.rb", "field :lit"},
                             {"ready?", "Hook", "app/models/hook.rb", "define_method(:ready?)"},
                             {"live?", "Hook", "app/models/hook.rb", "define_method"},
                             {"on?", "Both", "app/models/both.rb", "def on?"}};
    for (const auto &hit : hits)
        CHECK(predHit(root, hit[0], hit[1], hit[2], hit[3]));
    for (const char *name : {"title?", "orders?"})
        CHECK(!look(root, name, "Flag").found());
}

} // namespace

int rubyDefineTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    putDefine(dir.path());
    warmLang(dir.path());
    const char *hits[][3] = {{"plain_card", "Order", "define_method(:plain_card)"},
                             {"plain_card", "order", "define_method(:plain_card)"},
                             {"add_gift_card", "Order", "define_method"},
                             {"add_gift_card", "order", "define_method"},
                             {"add_voucher", "order", "define_method"},
                             {"cards", "order", "define_method(item)"}};
    for (const auto &hit : hits)
        CHECK(defineHit(dir.path(), hit[0], hit[1], hit[2]));
    CHECK(!look(dir.path(), "add_gift_card", "io").found());
    testPred();
    return g_fails;
}
