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
    return lookupDef(defSpot(root, QLatin1String(path), line, column, QLatin1String(name)));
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

bool localUse(const QString &root)
{
    return lookupAt(root, "path_normalizer.rb", 8, 4, "normalized").body.isEmpty()
        && lookupUse(defSpot(root, QStringLiteral("path_normalizer.rb"), 6, 4, QStringLiteral("normalized"))).line == 8
        && lookupUse(defSpot(root, QStringLiteral("recorder.rb"), 3, 54, QStringLiteral("normalized"))).line == 6;
}

bool paramShows(const LangDef &def, int line, const char *part)
{
    return def.line == line && def.signature.contains(QLatin1String(part)) && def.body.isEmpty()
        && !def.path.contains(QLatin1String("schema"));
}

bool paramUse(const QString &root)
{
    const LangSpot bind = defSpot(root, QStringLiteral("event.rb"), 2, 16, QStringLiteral("start_at"));
    return paramShows(lookupAt(root, "path_normalizer.rb", 3, 4, "prices"), 2, "def normalized(prices)")
        && paramShows(lookupAt(root, "event.rb", 3, 4, "start_at"), 2, "start_at:")
        && paramShows(lookupAt(root, "event.rb", 6, 4, "start_at"), 5, "def call(start_at)")
        && !lookupDef(bind).found() && lookupUse(bind).line == 3;
}

bool ifAssign(const QString &root)
{
    const LangDef def = lookupAt(root, "match.rb", 10, 4, "effective_price");
    return def.line == 4 && def.comment.contains(QLatin1String("bridge"))
        && def.signature.contains(QLatin1String("effective_price = if"))
        && def.body.contains(QLatin1String("else")) && def.body.trimmed().endsWith(QLatin1String("end"));
}

bool readerHead()
{
    const QString head = QStringLiteral("attr_reader :phone, :ticket");
    return rubyLineDeclares(head, QStringLiteral("phone"))
        && rubyLineDeclares(head, QStringLiteral("ticket"));
}

// A later symbol on the reader line opens a call, not the @name assignment.
bool readerLater(const QString &root)
{
    const LangSpot spot = defSpot(root, QStringLiteral("fetch.rb"), 11, 0, QStringLiteral("all_items"), {}, true);
    if (lookupDef(spot).found())
        return false;
    const LangDef call = lookupUse(spot);
    return call.line == 15 && !call.signature.contains(QLatin1String("attr_reader"));
}

// Old-side line number: the reader symbol opens a call, not the reader line.
int readerCall(const QString &root)
{
    const LangSpot spot = defSpot(root, QStringLiteral("order.rb"), 1, 0, QStringLiteral("phone"), {}, true);
    if (lookupDef(spot).found())
        return 0;
    const LangDef call = lookupUse(spot);
    return call.signature.contains(QLatin1String("attr_reader")) ? 0 : call.line;
}

// A name on a later line of attr_reader, used before a dot, opens `@name =`.
bool readerSplit(const QString &root)
{
    const LangDef opened = lookupAt(root, "later.rb", 18, 4, "claim");
    const LangSpot spot = defSpot(root, QStringLiteral("later.rb"), 22, 0, QStringLiteral("claim"), {}, true);
    if (lookupDef(spot).found())
        return false;
    const LangDef call = lookupUse(spot);
    return opened.line == 14 && opened.signature.contains(QLatin1String("@claim =")) && call.line == 18
        && !call.signature.contains(QLatin1String("attr_reader"));
}

bool readerUse(const QString &root)
{
    const LangDef opened = lookupDef(defSpot(root, QStringLiteral("order.rb"), 4, 32, QStringLiteral("phone")));
    return readerCall(root) == 4 && opened.line == 2 && readerHead() && readerLater(root) && readerSplit(root);
}

bool readerIvar(const QString &root)
{
    const LangDef use = lookupAt(root, "fetch.rb", 14, 4, "used_items");
    const LangDef mid = lookupAt(root, "fetch.rb", 15, 4, "all_items");
    const LangDef quiet = lookupAt(root, "fetch.rb", 16, 4, "other_items");
    const LangDef below = lookupAt(root, "later.rb", 5, 4, "token");
    return use.line == 6 && use.signature.contains(QLatin1String("@used_items ="))
        && mid.line == 5 && mid.signature.contains(QLatin1String("@all_items =")) && !quiet.found()
        && below.line == 9 && below.signature.contains(QLatin1String("@token =")) && readerUse(root);
}

void putLocal(const QString &root)
{
    CHECK(putFile(root, "path_normalizer.rb",
                  "class PathNormalizer\n  def normalized(prices)\n    prices\n  end\n  def call\n"
                  "    normalized = path.dup\n\n    normalized.gsub!(\"a\", \"b\")\n  end\nend\n"));
    CHECK(putFile(root, "recorder.rb",
                  "class Recorder\n  def normalize(attributes)\n"
                  "    attributes.each_with_object({}) do |(key, value), normalized|\n      next if value.nil?\n\n"
                  "      normalized[key]\n    end\n    normalized\n  end\nend\n"));
    CHECK(putFile(root, "match.rb",
                  "class Match\n  def price\n    # bridge\n    effective_price = if left\n      a\n    else\n      b\n"
                  "    end\n\n    effective_price\n  end\nend\n"));
    CHECK(putFile(root, "fetch.rb",
                  "class Fetch\n  def call\n    @other_items = []\n\n"
                  "    @all_items = []\n    @used_items = yield load\n  end\n\n  private\n\n"
                  "  attr_reader :user, :all_items, :used_items\n\n  def fetch_unused\n"
                  "    used_items.pluck(:id)\n    all_items\n    other_items\n  end\nend\n"));
    CHECK(putFile(root, "later.rb",
                  "class Later\n  attr_reader :token\n\n  def peek\n    token\n  end\n\n"
                  "  def call\n    @token = 1\n  end\nend\n"
                  "class Hold\n  def initialize\n    @claim = 1\n    @token = 2\n  end\n  def call\n"
                  "    claim.hold\n    token\n  end\n  attr_reader :token, # note\n              :claim\nend\n"));
    CHECK(putFile(root, "order.rb",
                  "class Order\n  attr_reader :phone, :ticket\n  def buyer\n"
                  "    PhonyRails.normalize_number(phone, country_code: 'RU')\n  end\nend\n"));
    CHECK(putFile(root, "db/schema.rb", "create_table \"events\" do |t|\n  t.datetime \"start_at\"\n  t.integer \"prices\"\nend\n"));
    CHECK(putFile(root, "event.rb",
                  "class Event\n  def self.call(start_at:)\n    start_at\n  end\n"
                  "  def call(start_at)\n    start_at\n  end\nend\n"));
}

} // namespace

int rubyLocalTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    putLocal(dir.path());
    warmLang(dir.path());
    CHECK(localUse(dir.path()) && paramUse(dir.path()) && ifAssign(dir.path()) && readerIvar(dir.path()));
    return g_fails;
}

bool blockShows(const QString &root)
{
    const LangDef def = lookupAt(root, "page.rb", 3, 7, "items");
    const LangSpot bind = defSpot(root, QStringLiteral("page.rb"), 2, 2, QStringLiteral("items"));
    return def.line == 2 && def.signature.contains(QLatin1String("items = load")) && !lookupDef(bind).found()
        && lookupUse(bind).line == 3;
}

bool scriptShows(const QString &root)
{
    const LangDef def = lookupAt(root, "script.rb", 2, 5, "items");
    return def.line == 1 && def.signature.contains(QLatin1String("items = load"));
}

bool blockHides(const QString &root)
{
    return !lookupAt(root, "after.rb", 4, 5, "items").found();
}

bool putBlockFiles(const QString &root)
{
    return putFile(root, "page.rb", "show_page do\n  items = load\n  show items\nend\n")
        && putFile(root, "script.rb", "items = load\nshow items\n")
        && putFile(root, "after.rb", "show_page do\n  items = 1\nend\nshow items\n");
}

int rubyBlockLocalTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid() && putBlockFiles(dir.path()));
    warmLang(dir.path());
    CHECK(blockShows(dir.path()) && scriptShows(dir.path()) && blockHides(dir.path()));
    return g_fails;
}
