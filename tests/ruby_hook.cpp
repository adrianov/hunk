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

void putHook(const QString &root)
{
    CHECK(putFile(root, "app/services/caching/base.rb",
                  "module Caching::Base\n"
                  "  def hash_key\n"
                  "    Digest::MD5.hexdigest(cache_init_params.presence || init_params)\n"
                  "  end\n"
                  "  def cache_init_params\n"
                  "    super if defined?(super)\n"
                  "  end\n"
                  "end\n"));
    CHECK(putFile(root, "app/services/any_query/by_region.rb",
                  "class AnyQuery::ByRegion\n"
                  "  prepend Caching::Base\n"
                  "  def cache_init_params\n"
                  "    { region: 1 }\n"
                  "  end\n"
                  "end\n"));
    CHECK(putFile(root, "app/models/admin_user.rb",
                  "class AdminUser\n"
                  "  validate :possibility_creating_admin_user_with_roles, if: :roles, "
                  "unless: :created_via_super_admin\n"
                  "  def possibility_creating_admin_user_with_roles\n"
                  "  end\n"
                  "end\n"));
    CHECK(putFile(root, "app/controllers/images/products_controller.rb",
                  "SIZES = %w[small].freeze\ndef show = SIZES.include?(params[:size])\n"));
    CHECK(putFile(root, "app/decorators/image_decorator.rb",
                  "SIZES = %w[thumb].freeze\nprivate_constant :SIZES\nDigest::MD5.hexdigest(Foo::Bar)\n"));
}

void checkHook(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/services/any_query/by_region.rb");
    spot.line = 3;
    spot.name = QLatin1String("cache_init_params");
    CHECK(!lookupDef(spot).found());
    CHECK(lookupUse(spot).path == QLatin1String("app/services/caching/base.rb"));
    CHECK(lookupUse(spot).signature.contains(QLatin1String("cache_init_params.presence")));
}

void checkCallback(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/models/admin_user.rb");
    spot.line = 3;
    spot.name = QLatin1String("possibility_creating_admin_user_with_roles");
    CHECK(!lookupDef(spot).found());
    CHECK(lookupUse(spot).line == 2);
}

void checkParenDef(const QString &root)
{
    CHECK(putFile(root, "app/services/product_images/backfill.rb",
                  "module ProductImages\n"
                  "  class Backfill\n"
                  "    def call = write_positions(ids, 0)\n"
                  "    def write_positions(ids, position)\n"
                  "      ids.each_slice(100) { |slice| Image.where(id: slice).update_all(position: position) }\n"
                  "    end\n"
                  "  end\n"
                  "end\n"));
    forgetLang();
    warmLang(root);
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/services/product_images/backfill.rb");
    spot.line = 4;
    spot.name = QLatin1String("write_positions");
    CHECK(!lookupDef(spot).found());
    CHECK(lookupUse(spot).line == 3);
    CHECK(lookupUse(spot).signature.contains(QLatin1String("write_positions(ids, 0)")));
}

void checkConstUse(const QString &root)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/controllers/images/products_controller.rb");
    spot.line = 1;
    spot.name = QLatin1String("SIZES");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.signature.contains(QLatin1String("SIZES.include?")) && use.body.isEmpty());
}

void putCaseUse(const QString &root)
{
    CHECK(putFile(root, "app/models/slot.rb", "class Slot\n  def url\n  end\nend\n"));
    CHECK(putFile(root, "app/services/slot_url.rb",
                  "def pick(kind)\n"
                  "  case kind\n"
                  "  when :a then Slot.new.url\n"
                  "  when :b then Slot.new.url\n"
                  "  end\n"
                  "end\n"));
    forgetLang();
    warmLang(root);
}

void checkCaseUse(const QString &root)
{
    putCaseUse(root);
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/models/slot.rb");
    spot.line = 2;
    spot.name = QLatin1String("url");
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.path == QLatin1String("app/services/slot_url.rb") && use.line == 3
          && use.signature.contains(QLatin1String("case kind"))
          && use.signature.contains(QLatin1String("when :a then Slot.new.url")) && use.body.isEmpty());
}

void putCacheClash(const QString &root, const char *client)
{
    CHECK(putFile(root, "app/services/time_slots/client.rb", client));
    CHECK(putFile(root, "app/controllers/api/v1/personalised_products_controller.rb",
                  "class PersonalisedProductsController\n"
                  "  def show = Rails.cache.fetch(cache_key)\n"
                  "  def cache_key = [user_id]\n"
                  "end\n"));
}

LangSpot cacheSpot(const QString &root, int line)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/services/time_slots/client.rb");
    spot.line = line;
    spot.name = QLatin1String("cache_key");
    return spot;
}

void checkForeignQuiet(const QString &root)
{
    putCacheClash(root, "module TimeSlots\n"
                        "  class Client\n"
                        "    def cache_key = [shop_number.to_s, receive_by]\n"
                        "  end\n"
                        "end\n");
    forgetLang();
    warmLang(root);
    const LangSpot spot = cacheSpot(root, 3);
    CHECK(!lookupDef(spot).found());
    CHECK(!lookupUse(spot).found());
}

void checkForeignOwned(const QString &root)
{
    putCacheClash(root, "module TimeSlots\n"
                        "  class Client\n"
                        "    def fetch = Rails.cache.fetch(cache_key)\n"
                        "    def cache_key = [shop_number.to_s, receive_by]\n"
                        "  end\n"
                        "end\n");
    forgetLang();
    warmLang(root);
    const LangSpot spot = cacheSpot(root, 4);
    CHECK(!lookupDef(spot).found());
    CHECK(lookupUse(spot).path == spot.path && lookupUse(spot).line == 3);
}

LangSpot httpSpot(const QString &root, const char *path, int line)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.name = QLatin1String("http");
    spot.line = line;
    spot.onDef = true;
    return spot;
}

void checkDefDrift(const QString &root)
{
    CHECK(putFile(root, "app/services/time_slots/http.rb",
                  "module TimeSlots\n"
                  "  class Client\n"
                  "    def call\n"
                  "      http.get('/slots')\n"
                  "    end\n"
                  "    def other\n"
                  "      1\n"
                  "    end\n"
                  "    def http\n"
                  "      HTTP.timeout(1)\n"
                  "    end\n"
                  "  end\n"
                  "end\n"));
    forgetLang();
    warmLang(root);
    const LangSpot spot = httpSpot(root, "app/services/time_slots/http.rb", 6);
    CHECK(!lookupDef(spot).found());
    CHECK(lookupUse(spot).line == 4);
    CHECK(lookupUse(spot).signature.contains(QLatin1String("http.get")));
}

void putStringClash(const QString &root)
{
    QFile::remove(QDir(root).filePath(QLatin1String("app/services/time_slots/http.rb")));
    CHECK(putFile(root, "app/services/time_slots/client.rb",
                  "module TimeSlots\n"
                  "  class Client\n"
                  "    def call\n"
                  "      http.get('/slots')\n"
                  "    end\n"
                  "    def http\n"
                  "      HTTP\n"
                  "    end\n"
                  "  end\n"
                  "end\n"));
    CHECK(putFile(root, "lib/telemetry/instrumentation/aws_sdk/handler.rb",
                  "module Aws::Client\n"
                  "  def call\n"
                  "    { 'http.response.status_code' => context.http_response.status_code }\n"
                  "  end\n"
                  "end\n"));
}

void checkStringNotUse(const QString &root)
{
    putStringClash(root);
    forgetLang();
    warmLang(root);
    const LangSpot spot = httpSpot(root, "app/services/time_slots/client.rb", 6);
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.path == spot.path && use.signature.contains(QLatin1String("http.get")));
}

void putFailureClash(const QString &root, bool localCall)
{
    const char *client = localCall ? "module TimeSlots\n"
                                     "  class Client\n"
                                     "    def call\n"
                                     "      failure(errors)\n"
                                     "    end\n"
                                     "    def failure(errors)\n"
                                     "      { ok: false, errors: errors }\n"
                                     "    end\n"
                                     "  end\n"
                                     "end\n"
                                   : "module TimeSlots\n"
                                     "  class Client\n"
                                     "    def failure(errors)\n"
                                     "      { ok: false, errors: errors }\n"
                                     "    end\n"
                                     "  end\n"
                                     "end\n";
    CHECK(putFile(root, "app/services/time_slots/client.rb", client));
    CHECK(putFile(root, "app/services/online_activity/complete.rb",
                  "module OnlineActivity\n"
                  "  module Http\n"
                  "    class Client\n"
                  "    end\n"
                  "  end\n"
                  "  class Complete\n"
                  "    def call\n"
                  "      handle_failure(result.failure)\n"
                  "    end\n"
                  "  end\n"
                  "end\n"));
}

LangSpot failureSpot(const QString &root, int line)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String("app/services/time_slots/client.rb");
    spot.name = QLatin1String("failure");
    spot.line = line;
    spot.onDef = true;
    return spot;
}

void checkForeignFailure(const QString &root)
{
    putFailureClash(root, true);
    forgetLang();
    warmLang(root);
    const LangSpot spot = failureSpot(root, 6);
    CHECK(!lookupDef(spot).found());
    const LangDef use = lookupUse(spot);
    CHECK(use.path == spot.path && use.signature.contains(QLatin1String("failure(errors)")));
}

void checkFailureQuiet(const QString &root)
{
    putFailureClash(root, false);
    forgetLang();
    warmLang(root);
    const LangSpot spot = failureSpot(root, 3);
    CHECK(!lookupDef(spot).found());
    CHECK(!lookupUse(spot).found());
}

void checkForeignHooks(const QString &root)
{
    checkCaseUse(root);
    checkForeignQuiet(root);
    checkForeignOwned(root);
    checkDefDrift(root);
    checkStringNotUse(root);
    checkForeignFailure(root);
    checkFailureQuiet(root);
}

} // namespace

int rubyHookTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    putHook(dir.path());
    warmLang(dir.path());
    checkHook(dir.path());
    checkCallback(dir.path());
    checkParenDef(dir.path());
    checkConstUse(dir.path());
    checkForeignHooks(dir.path());
    return g_fails;
}
