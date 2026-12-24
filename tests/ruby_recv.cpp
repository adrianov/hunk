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

bool putFile(const QString &root, const char *rel, const char *text)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(QLatin1String(text).toUtf8()) >= 0;
}

bool warmed(void (*files)(const QString &), bool (*hit)(const QString &))
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    files(dir.path());
    warmLang(dir.path());
    return hit(dir.path());
}

void schemaFiles(const QString &root)
{
    CHECK(putFile(root, "db/schema.rb",
                  "create_table \"online_orders\" do |t|\n  t.float \"final_delivery_price\", precision: 8, scale: 2\nend\n"
                  "create_table \"addresses\" do |t|\n  t.string \"city\"\nend\n"
                  "create_table \"statuses\" do |t|\n  t.string \"name\"\nend\n"));
    CHECK(putFile(root, "db/clickhouse_schema.rb", "create_table \"prices\" do |t|\n  t.float \"current\"\nend\n"));
}

LangDef columnDef(const QString &root, const QString &name, const QString &receiver)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app/build.rb");
    spot.name = name;
    spot.receiver = receiver;
    return lookupDef(spot);
}

bool orderColumn(const QString &root)
{
    const LangDef def = columnDef(root, QStringLiteral("final_delivery_price"), QStringLiteral("@online_order"));
    return def.path == QLatin1String("db/schema.rb") && def.signature.contains(QLatin1String("precision: 8"))
        && def.comment.contains(QLatin1String("online_orders"));
}

bool priceColumn(const QString &root)
{
    return columnDef(root, QStringLiteral("current"), QStringLiteral("price")).path.endsWith(QLatin1String("clickhouse_schema.rb"))
        && columnDef(root, QStringLiteral("current"), QStringLiteral("prices")).path.endsWith(QLatin1String("clickhouse_schema.rb"));
}

bool sColumn(const QString &root)
{
    return columnDef(root, QStringLiteral("city"), QStringLiteral("address")).comment.contains(QLatin1String("addresses"))
        && columnDef(root, QStringLiteral("name"), QStringLiteral("status")).comment.contains(QLatin1String("statuses"));
}

bool goldColumn(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app/models/user.rb");
    spot.line = 5;
    spot.name = QStringLiteral("product_gold_erp_id");
    const LangDef def = lookupDef(spot);
    return def.comment.contains(QLatin1String("favorites")) && def.signature.contains(QLatin1String("null: false"));
}

bool sessionColumn(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app/models/user.rb");
    spot.line = 2;
    spot.name = QStringLiteral("manzana_session_id");
    return lookupDef(spot).comment.contains(QLatin1String("users"));
}

void goldFiles(const QString &root)
{
    CHECK(putFile(root, "db/schema.rb",
                  "create_table \"cart_items\" do |t|\n  t.string \"product_gold_erp_id\", null: false\nend\n"
                  "create_table \"favorites\" do |t|\n  t.string \"product_gold_erp_id\", null: false\nend\n"
                  "create_table \"users\" do |t|\n  t.string \"manzana_session_id\"\nend\n"
                  "create_table \"sessions\" do |t|\n  t.string \"manzana_session_id\"\nend\n"));
    CHECK(putFile(root, "app/models/user.rb",
                  "def manzana?\n  manzana_session_id.present?\nend\ndef ids\n  favorites.pluck(:product_gold_erp_id)\nend\n"));
}

void testBareColumn()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    goldFiles(root);
    warmLang(root);
    CHECK(goldColumn(root) && sessionColumn(root));
    LangSpot quiet;
    quiet.root = root;
    quiet.path = QStringLiteral("app/services/note.rb");
    quiet.name = QStringLiteral("product_gold_erp_id");
    CHECK(!lookupDef(quiet).found());
}

void testSchemaColumn()
{
    CHECK(warmed(schemaFiles, [](const QString &root) { return orderColumn(root) && priceColumn(root) && sColumn(root); }));
}

void callFiles(const QString &root)
{
    CHECK(putFile(root, "app/services/carts/build.rb", "class Build\n  def self.call\n    1\n  end\nend\n"));
    CHECK(putFile(root, "app/services/products/fields.rb",
                  "module Products\n  class AdditionalFieldsFromPostgres\n    def self.call\n      2\n    end\n  end\nend\n"));
}

bool classCall(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app/services/carts/build.rb");
    spot.name = QStringLiteral("call");
    spot.receiver = QStringLiteral("Products::AdditionalFieldsFromPostgres");
    const LangDef def = lookupDef(spot);
    return def.path.endsWith(QLatin1String("fields.rb")) && def.body.contains(QLatin1String("2"));
}

void testClassCall()
{
    CHECK(warmed(callFiles, classCall));
}

bool writeCall(const QString &root, const char *path, const char *receiver)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.name = QStringLiteral("write");
    spot.receiver = QLatin1String(receiver);
    return lookupDef(spot).path.endsWith(QLatin1String("sentry_event.rb"));
}

void testLocalCall()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "sentry_event.rb", "class SentryEvent\n  def write(obj, key, value)\n    1\n  end\nend\n"));
    CHECK(putFile(root, "stocks.rb", "def proceed_file\n  open_writer do |io|\n    io.write(\"a\")\n  end\nend\n"));
    CHECK(putFile(root, "other.rb", "write(1)\n"));
    warmLang(root);
    CHECK(!writeCall(root, "stocks.rb", "io") && writeCall(root, "other.rb", "") && writeCall(root, "use.rb", "SentryEvent"));
}

LangDef metricDef(const QString &root, const char *name)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/build.rb");
    spot.name = QLatin1String(name);
    spot.receiver = QLatin1String("Telemetry::Metrics::VirtualProducts");
    return lookupDef(spot);
}

bool metricHit(const QString &root, const char *name, const char *bit)
{
    const LangDef def = metricDef(root, name);
    return def.signature.contains(QLatin1String(bit)) && !def.signature.contains(QLatin1String("class "));
}

bool dslHit(const QString &root, const char *name, const char *bit)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/post.rb");
    spot.name = QLatin1String(name);
    spot.receiver = QLatin1String("Post");
    return lookupDef(spot).signature.contains(QLatin1String(bit));
}

void testDsl()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "app/models/post.rb",
                  "class Post\n  has_many :comments\n  has_one :author\n  def title\n    has_many :nope\n  end\n"
                  "  enum status: { open: 0 }\nend\n"));
    warmLang(root);
    CHECK(dslHit(root, "comments", "has_many") && dslHit(root, "author", "has_one") && dslHit(root, "status", "enum"));
    CHECK(!dslHit(root, "nope", "has_many"));
}

bool looseMetric(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("spec/http_spec.rb");
    spot.name = QStringLiteral("active_requests");
    spot.receiver = QStringLiteral("http");
    const LangDef def = lookupDef(spot);
    return def.path.endsWith(QLatin1String("metrics/http.rb")) && def.signature.contains(QLatin1String("up_down(:active_requests"));
}

void testLooseMetric()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "lib/telemetry/metrics/http.rb",
                  "class Telemetry::Metrics::Http < Base\n  up_down(:active_requests, 'client')\nend\n"));
    CHECK(putFile(root, "lib/telemetry/metrics/server.rb",
                  "class Telemetry::Metrics::Server < Base\n  up_down(:active_requests, 'server')\nend\n"));
    warmLang(root);
    CHECK(looseMetric(root));
}

void testMetric()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "lib/telemetry/metrics/virtual_products.rb",
                  "class Telemetry::Metrics::VirtualProducts < Base\n"
                  "  counter(:download, 'document')\n"
                  "  counter(:missing_items, 'Missing items', unit: '{item}')\n"
                  "  histogram(:operation_duration, 'Duration',\n            buckets: [1])\nend\n"));
    warmLang(root);
    CHECK(metricHit(root, "missing_items", "counter(:missing_items") && metricHit(root, "operation_duration", "buckets:"));
    CHECK(metricHit(root, "download", "counter(:download") && metricDef(root, "download").body.isEmpty());
}

void testClassReceiver()
{
    const QString add = QStringLiteral("Telemetry::Metrics::VirtualProducts.errors.add(operation: 'cart_build')");
    CHECK(rubyReceiver(add, add.indexOf(QLatin1String("add("))) == QLatin1String("Telemetry::Metrics::VirtualProducts.errors"));
    CHECK(rubyReceiver(add, add.indexOf(QLatin1String("errors"))) == QLatin1String("Telemetry::Metrics::VirtualProducts"));
}

void testDurationReceiver()
{
    const QString measure = QStringLiteral("Telemetry::Metrics::VirtualProducts.operation_duration.measure");
    CHECK(rubyReceiver(measure, measure.lastIndexOf(QLatin1String("measure")))
          == QLatin1String("Telemetry::Metrics::VirtualProducts.operation_duration"));
}

void testPlainReceiver()
{
    const QString local = QStringLiteral("io.write(\"a\")");
    const QString city = QStringLiteral("user.address.city");
    CHECK(rubyReceiver(local, local.indexOf(QLatin1String("write"))) == QLatin1String("io"));
    CHECK(rubyReceiver(city, city.lastIndexOf(QLatin1String("city"))) == QLatin1String("address"));
}

bool chainHit(const QString &root, const char *name, const char *receiver, const char *bit)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("app/build.rb");
    spot.name = QLatin1String(name);
    spot.receiver = QLatin1String(receiver);
    const LangDef def = lookupDef(spot);
    return def.path.endsWith(QLatin1String("recorder.rb")) && def.signature.contains(QLatin1String(bit));
}

void chainFiles(const QString &root)
{
    CHECK(putFile(root, "lib/telemetry/metrics/base.rb",
                  "class Telemetry::Metrics::Base\n  class << self\n"
                  "    def counter(...) = define_instrument(:create_counter, ...)\n"
                  "    def histogram(method_name, description, buckets: nil)\n"
                  "      register_buckets(method_name, buckets) if buckets\n"
                  "      define_instrument(:create_histogram, method_name, description)\n    end\n"
                  "    def register_buckets(name, buckets)\n"
                  "      OpenTelemetry::SDK::Metrics::Aggregation::ExplicitBucketHistogram.new(boundaries: buckets)\n"
                  "    end\n"
                  "    def define_instrument(create, method_name, description, unit: nil, name: nil)\n"
                  "      published = name || \"#{self.name.demodulize.underscore}.#{method_name}\"\n"
                  "      var = :\"@#{method_name}\"\n"
                  "      define_singleton_method(method_name) do\n"
                  "        instance_variable_set(var, Telemetry::Metrics::Recorder.new(create, name: published))\n"
                  "      end\n    end\n"
                  "  end\nend\n"));
    CHECK(putFile(root, "lib/telemetry/metrics/recorder.rb",
                  "class Telemetry::Metrics::Recorder\n  def add(value = 1)\n    1\n  end\n  def measure\n    2\n  end\nend\n"));
    CHECK(putFile(root, "lib/telemetry/metrics/virtual_products.rb",
                  "class Telemetry::Metrics::VirtualProducts < Telemetry::Metrics::Base\n"
                  "  counter(:errors, 'errors')\n  histogram(:operation_duration, 'duration')\nend\n"));
    CHECK(putFile(root, "app/other.rb", "class Other\n  def add\n    9\n  end\nend\n"));
}

bool chainHits(const QString &root)
{
    return chainHit(root, "add", "Telemetry::Metrics::VirtualProducts.errors", "def add")
        && chainHit(root, "measure", "Telemetry::Metrics::VirtualProducts.operation_duration", "def measure")
        && !chainHit(root, "add", "io", "def add") && !chainHit(root, "add", "errors", "def add")
        && metricHit(root, "errors", "counter(:errors");
}

void testChain()
{
    CHECK(warmed(chainFiles, chainHits));
}

bool feedHit(const QString &root, const char *path, int line, const char *text)
{
    const QString row = QLatin1String(text);
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.column = row.indexOf(QLatin1String("measure"));
    spot.name = QStringLiteral("measure");
    const QString lead = rubyLead(spot, row);
    spot.receiver = lead.isEmpty() ? QStringLiteral("generate_duration") : lead;
    const LangDef def = lookupDef(spot);
    return def.path.endsWith(QLatin1String("metrics/measure.rb")) && def.signature.contains(QLatin1String("def measure"));
}

void feedFiles(const QString &root)
{
    CHECK(putFile(root, "app/jobs/data_export_job.rb",
                  "class DataExportJob\n"
                  "  def perform\n"
                  "    metrics.generate_duration.measure(\n"
                  "      attributes: { operation: 'generate_file' }\n"
                  "    )\n"
                  "  end\n"
                  "  def metrics = Telemetry::Metrics::ProductFeeds\n"
                  "end\n"));
    CHECK(putFile(root, "app/plain.rb",
                  "class Plain\n  def perform\n    metrics.generate_duration.measure(operation: 'x')\n  end\nend\n"));
    CHECK(putFile(root, "lib/telemetry/metrics/base.rb",
                  "class Telemetry::Metrics::Base\n  class << self\n"
                  "    def register(method_name, name = nil)\n"
                  "      define_singleton_method(method_name) { name }\n    end\n  end\nend\n"));
    CHECK(putFile(root, "lib/telemetry/metrics/product_feeds.rb",
                  "class Telemetry::Metrics::ProductFeeds < Telemetry::Metrics::Base\n"
                  "  register(:generate_duration) do |name|\n"
                  "    Telemetry.meter.create_histogram(name, unit: 's')\n"
                  "  end\nend\n"));
    CHECK(putFile(root, "lib/telemetry/metrics/measure.rb",
                  "module Telemetry::Metrics::Measure\n  def measure(attributes: {})\n    1\n  end\nend\n"));
    CHECK(putFile(root, "lib/telemetry/metrics.rb",
                  "module Telemetry\n  module Metrics\n    def setup\n"
                  "      OpenTelemetry::SDK::Metrics::Instrument::Histogram.prepend (\n"
                  "        Measure)\n"
                  "    end\n  end\nend\n"));
    CHECK(putFile(root, "app/other.rb", "class Other\n  def measure\n    9\n  end\nend\n"));
}

bool feedHits(const QString &root)
{
    return feedHit(root, "app/jobs/data_export_job.rb", 3, "    metrics.generate_duration.measure(")
        && !feedHit(root, "app/plain.rb", 3, "    metrics.generate_duration.measure(operation: 'x')");
}

void testFeed()
{
    CHECK(warmed(feedFiles, feedHits));
}

} // namespace

LangDef superAt(const QString &root, const char *path, int line)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.name = QStringLiteral("super");
    return lookupDef(spot);
}

bool parentSuper(const QString &root)
{
    const LangDef def = superAt(root, "child.rb", 8);
    return def.path == QLatin1String("child.rb") && def.line == 2 && def.body.contains(QLatin1String("1"));
}

bool prependSuper(const QString &root)
{
    const LangDef def = superAt(root, "plug.rb", 3);
    return def.path == QLatin1String("only.rb") && def.body.contains(QLatin1String("2"));
}

bool manySuper(const QString &root)
{
    const LangDef def = superAt(root, "plug.rb", 3);
    return def.signature.contains(QLatin1String("a.rb:")) && def.signature.contains(QLatin1String("b.rb:"))
        && def.signature.contains(QLatin1String("3")) && def.signature.contains(QLatin1String("4"));
}

void superFiles(const QString &root)
{
    CHECK(putFile(root, "child.rb", "class Parent\n  def call\n    1\n  end\nend\nclass Child < Parent\n  def call\n    super\n  end\nend\n"));
    CHECK(putFile(root, "plug.rb", "module Plug\n  def call\n    super\n  end\nend\n"));
    CHECK(putFile(root, "only.rb", "class Only\n  prepend Plug\n  def call\n    2\n  end\nend\n"));
}

void manyFiles(const QString &root)
{
    CHECK(putFile(root, "plug.rb", "module Plug\n  def call\n    super\n  end\nend\n"));
    CHECK(putFile(root, "a.rb", "class A\n  prepend Plug\n  def call\n    3\n  end\nend\n"));
    CHECK(putFile(root, "b.rb", "class B\n  prepend Plug\n  def call\n    4\n  end\nend\n"));
}

void testSuper()
{
    CHECK(warmed(superFiles, [](const QString &root) { return parentSuper(root) && prependSuper(root); }));
}

bool batchHit(const QString &root, const char *path, const char *name, const char *bit)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.name = QLatin1String(name);
    return langSought(root, spot.name) && lookupDef(spot).body.contains(QLatin1String(bit));
}

void seekPair(const QString &root)
{
    QThreadPool pool;
    pool.start([&root] { langEnsure(root, QStringLiteral("foo")); });
    pool.start([&root] { langEnsure(root, QStringLiteral("bar")); });
    pool.waitForDone();
}

void testSeekBatch()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "a.rb", "def foo\n  1\nend\n"));
    CHECK(putFile(root, "b.rb", "def bar\n  2\nend\n"));
    warmLang(root);
    seekPair(root);
    CHECK(batchHit(root, "a.rb", "foo", "1") && batchHit(root, "b.rb", "bar", "2"));
}

bool lateDef(const QString &root)
{
    const LangSpot spot = defSpot(root, QStringLiteral("job.rb"), 2, 3, QStringLiteral("zero_out"));
    const bool missed = !lookupDef(spot).found();
    CHECK(putFile(root, "stock.rb", "class Stock\n  def self.zero_out\n    0\n  end\nend\n"));
    forgetLang();
    return missed && lookupDef(spot).path == QLatin1String("stock.rb");
}

void testLateDef()
{
    CHECK(warmed([](const QString &root) { CHECK(putFile(root, "job.rb", "Stock.where(id: 1)\n  .zero_out\n")); }, lateDef));
}

void builtFiles(const QString &root)
{
    CHECK(putFile(root, "app/services/builder.rb",
                  "class Builder\n  def self.call\n    0\n  end\n  def call\n    1\n  end\nend\n"));
    CHECK(putFile(root, "app/services/orders/builder.rb",
                  "class Orders::Builder\n  def call\n    2\n  end\nend\n"));
    CHECK(putFile(root, "build.rb",
                  "Builder.new(\n  id: 1\n).call\nBuilder.new.call\nBuilder.new(id: 1).call\n"
                  "Orders::Builder.new(\n  id: 1\n).call\n"
                  "Builder.new(id: 1)&.call\n"
                  "Builder.new(\n  id: 1\n)\n  .call\n"
                  "Builder.new(\n  id: 1\n\n).call\n"));
}

bool builtCall(const QString &root, int line, int column, const char *text)
{
    const QString receiver = rubyNewRecv(root, QStringLiteral("build.rb"), line, column, QLatin1String(text));
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("build.rb");
    spot.line = line;
    spot.column = column;
    spot.name = QStringLiteral("call");
    spot.receiver = receiver;
    const LangDef def = lookupDef(spot);
    return receiver == QLatin1String("Builder.new") && def.signature.contains(QLatin1String("def call"))
        && def.body.contains(QLatin1String("1"));
}

bool nestedCall(const QString &root)
{
    const QString receiver = rubyNewRecv(root, QStringLiteral("build.rb"), 8, 2, QStringLiteral(").call"));
    LangSpot spot;
    spot.root = root;
    spot.path = QStringLiteral("build.rb");
    spot.name = QStringLiteral("call");
    spot.receiver = receiver;
    const LangDef def = lookupDef(spot);
    return receiver == QLatin1String("Orders::Builder.new") && def.body.contains(QLatin1String("2"));
}

bool safeCall(const QString &root)
{
    return builtCall(root, 9, 20, "Builder.new(id: 1)&.call") && builtCall(root, 13, 3, "  .call")
        && builtCall(root, 17, 2, ").call");
}

bool builtHits(const QString &root)
{
    return builtCall(root, 3, 2, ").call") && builtCall(root, 4, 12, "Builder.new.call")
        && builtCall(root, 5, 19, "Builder.new(id: 1).call") && nestedCall(root) && safeCall(root);
}

void testBuiltCall()
{
    CHECK(warmed(builtFiles, builtHits));
}

void testManySuper()
{
    CHECK(warmed(manyFiles, manySuper));
}

int rubyRecvTests()
{
    testSchemaColumn();
    testSuper();
    testManySuper();
    testSeekBatch();
    testLateDef();
    testBuiltCall();
    testBareColumn();
    testClassCall();
    testLocalCall();
    testDsl();
    testMetric();
    testClassReceiver();
    testDurationReceiver();
    testPlainReceiver();
    testChain();
    testFeed();
    testLooseMetric();
    return g_fails;
}
