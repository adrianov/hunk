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

LangSpot spotAt(const QString &root, const char *path, int line, const char *name)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.name = QLatin1String(name);
    return spot;
}

void testCallUse(const QString &root)
{
    const LangSpot spot = spotAt(root, "app/services/tags/add_price.rb", 2, "call");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.line == 2
          && use.signature.contains(QLatin1String(
              "Tags::AddPrice.call(\n    tags: tags,\n    discount: discount\n  )")));
}

void testOwnCall(const QString &root)
{
    const LangDef checkout = lookupUse(spotAt(root, "app/services/orders/checkout.rb", 2, "call"));
    CHECK(checkout.path == QLatin1String("app/orders.rb") && checkout.line == 4);
    const LangDef built = lookupUse(spotAt(root, "app/services/orders/builder.rb", 2, "call"));
    CHECK(built.path == QLatin1String("app/orders.rb") && built.line == 3);
}

void testClassUse(const QString &root)
{
    const LangSpot spot = spotAt(root, "lib/app/metrics/counter.rb", 1, "App::Metrics::Counter");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.path == QLatin1String("app/record.rb"));
    CHECK(use.line == 1);
}

void testConcernUse(const QString &root)
{
    const LangSpot spot = spotAt(root, "app/models/concerns/mixable.rb", 2, "volume");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.path == QLatin1String("app/interactors/matching/match.rb"));
    CHECK(use.signature.contains(QLatin1String("ask.volume")));
}

void testBareUse(const QString &root)
{
    const LangSpot spot = spotAt(root, "app/models/concerns/order_history.rb", 5, "change_context");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.line == 3);
    CHECK(use.signature.contains(QLatin1String("context: change_context")));
    testConcernUse(root);
}

void testShortUse(const QString &root)
{
    const LangSpot spot = spotAt(root, "app/services/products/source.rb", 2, "model");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.path == QLatin1String("app/services/products/find.rb"));
    CHECK(use.signature.contains(QLatin1String("Source.model")));
}
void testMethodUse(const QString &root)
{
    const LangSpot spot = spotAt(root, "lib/app/metrics/counter.rb", 4, "add");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.path == QLatin1String("app/record.rb"));
    CHECK(use.line == 2);
    CHECK(use.signature.contains(QLatin1String(".add")));
    testCallUse(root);
    testOwnCall(root);
}

void testInitMore(const QString &root)
{
    const LangSpot spot = spotAt(root, "lib/app/metrics/counter.rb", 2, "initialize");
    CHECK(!lookupDef(spot).found());
    CHECK(moreUse(spot) == QLatin1String("App::Metrics::Counter"));
}

void testInitUse(const QString &root)
{
    testInitMore(root);
    const LangSpot spot = spotAt(root, "lib/app/metrics/counter.rb", 2, "initialize");
    CHECK(lookupDef(spotAt(root, "app/record.rb", 1, "App::Metrics::Counter")).line == 1);
    CHECK(lookupUse(spot).path == QLatin1String("app/record.rb"));
    CHECK(lookupUse(spot).signature.contains(QLatin1String(".new")));
}

void putHistory(const QString &root)
{
    const char *history = "module OrderHistory\n"
                          "  def log\n"
                          "    details = { context: change_context }\n"
                          "  end\n"
                          "  def change_context\n"
                          "    Current.change_context\n"
                          "  end\n"
                          "end\n";
    const char *concern = "module Mixable\n"
                          "  def volume(currency = nil)\n"
                          "    converted_volume(currency)\n"
                          "  end\n"
                          "end\n";
    const char *host = "class Host\n"
                       "  include Mixable\n"
                       "end\n";
    const char *match = "module Matching\n"
                        "  class Match\n"
                        "    def call\n"
                        "      ask.volume(currency)\n"
                        "    end\n"
                        "  end\n"
                        "end\n";
    CHECK(putFile(root, "app/models/concerns/order_history.rb", history));
    CHECK(putFile(root, "app/models/concerns/mixable.rb", concern));
    CHECK(putFile(root, "app/models/host.rb", host));
    CHECK(putFile(root, "app/interactors/matching/match.rb", match));
    CHECK(putFile(root, "app/other.rb", "Other.volume(1)\n"));
}

void putModel(const QString &root)
{
    const char *source = "class Products::Source\n"
                         "  def self.model = postgres?\n"
                         "end\n";
    const char *find = "include Dry::Monads[:result]\n"
                       "fallback = Source.model\n";
    const char *sourceSpec = "RSpec.describe Products::Source do\n"
                             "  expect(described_class.model).to eq(1)\n"
                             "end\n";
    CHECK(putFile(root, "app/services/products/source.rb", source));
    CHECK(putFile(root, "app/services/products/find.rb", find));
    CHECK(putFile(root, "spec/services/products/source_spec.rb", sourceSpec));
}

void putCall(const QString &root)
{
    CHECK(putFile(root, "app/services/tags/add_price.rb",
                  "class Tags::AddPrice\n"
                  "  def self.call(...) = new(...).call\n"
                  "  def call\n"
                  "  end\n"
                  "end\n"));
    CHECK(putFile(root, "app/services/tags/build.rb",
                  "def build\n"
                  "  Tags::AddPrice.call(\n"
                  "    tags: tags,\n"
                  "    discount: discount\n"
                  "  )\n"
                  "end\n"));
    CHECK(putFile(root, "app/services/orders/checkout.rb", "class Orders::Checkout\n  def call\n  end\nend\n"));
    CHECK(putFile(root, "app/services/orders/builder.rb", "class Orders::Builder\n  def call\n  end\nend\n"));
    CHECK(putFile(root, "app/orders.rb",
                  "Orders::Builder.new(\n  id: 1\n).call\nOrders::Checkout.call(\n  id: 1\n)\n"));
}

void putCounter(const QString &root)
{
    const char *counter = "class App::Metrics::Counter\n"
                          "  def initialize(instrument, name:)\n"
                          "  end\n"
                          "  def add(value:)\n"
                          "  end\n"
                          "end\n";
    const char *record = "metric = App::Metrics::Counter.new(instrument, name: \"rows\")\n"
                         "metric.add(value: 1)\n";
    const char *spec = "App::Metrics::Counter.new(nil, name: \"x\")\n";
    const char *other = "basket.add(value: 1)\n";
    CHECK(putFile(root, "lib/app/metrics/counter.rb", counter));
    CHECK(putFile(root, "app/record.rb", record));
    CHECK(putFile(root, "spec/counter_spec.rb", spec));
    CHECK(putFile(root, "app/other.rb", other));
    putCall(root);
}

} // namespace

int rubyTypeTests();
int rubyHookTests();

int rubyUseTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    putCounter(root);
    putModel(root);
    putHistory(root);
    warmLang(root);
    testInitUse(root);
    testClassUse(root);
    testMethodUse(root);
    testShortUse(root);
    testBareUse(root);
    return g_fails + rubyTypeTests() + rubyHookTests();
}
