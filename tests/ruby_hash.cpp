// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"
#include "LangTune.hpp"
#include "SyntaxRule.hpp"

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

LangSpot spotAt(const QString &root, const char *path, int line, const QString &text, const char *name)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.line = line;
    spot.column = text.indexOf(QLatin1String(name));
    spot.name = QLatin1String(name);
    return spot;
}

const char *kUser = "class User\n"
                    "  CODES = { missing: 'U1',\n"
                    "            invalid: 'U2' }.freeze\n"
                    "  OTHER = { missing: 'U3' }.freeze\n"
                    "  ROCKET = { :gone => 'U4' }.freeze\n"
                    "end\n";

const char *kCheck = "User::CODES.fetch(:missing)\n"
                     "User::OTHER[:missing]\n"
                     "User::CODES[:invalid]\n"
                     "User::ROCKET.fetch(:gone)\n"
                     "params[:missing]\n"
                     "User::CODES.dig(:invalid)\n";

const char *kOrder = "class Order\n"
                     "  def missing\n"
                     "    1\n"
                     "  end\n"
                     "  def call\n"
                     "    { missing: 1 }\n"
                     "  end\n"
                     "end\n";

bool putHash(const QString &root)
{
    return putFile(root, "app/models/user.rb", kUser) && putFile(root, "app/services/check.rb", kCheck)
        && putFile(root, "app/models/order.rb", kOrder)
        && putFile(root, "db/schema.rb", "create_table \"users\" do |t|\n  t.string \"missing\"\nend\n");
}

void checkRead(const QString &root, int line, const QString &text, const char *name, int defLine)
{
    const LangDef def = lookupDef(spotAt(root, "app/services/check.rb", line, text, name));
    CHECK(def.path == QLatin1String("app/models/user.rb") && def.line == defLine);
}

void testHashRead(const QString &root)
{
    checkRead(root, 1, QStringLiteral("User::CODES.fetch(:missing)"), "missing", 2);
    checkRead(root, 2, QStringLiteral("User::OTHER[:missing]"), "missing", 4);
    checkRead(root, 3, QStringLiteral("User::CODES[:invalid]"), "invalid", 3);
    checkRead(root, 4, QStringLiteral("User::ROCKET.fetch(:gone)"), "gone", 5);
    checkRead(root, 6, QStringLiteral("User::CODES.dig(:invalid)"), "invalid", 3);
}

void testHashPlain(const QString &root)
{
    const QString line = QStringLiteral("params[:missing]");
    const LangDef def = lookupDef(spotAt(root, "app/services/check.rb", 5, line, "missing"));
    CHECK(def.path == QLatin1String("db/schema.rb"));
}

void checkUse(const QString &root, int line, const QString &text, const char *name, const char *part)
{
    const LangDef use = lookupUse(spotAt(root, "app/models/user.rb", line, text, name));
    CHECK(use.path == QLatin1String("app/services/check.rb") && use.signature.contains(QLatin1String(part)));
}

void testHashUse(const QString &root)
{
    checkUse(root, 2, QStringLiteral("  CODES = { missing: 'U1',"), "missing", "CODES.fetch(:missing)");
    const QString later = QStringLiteral("            invalid: 'U2' }.freeze");
    const LangDef next = lookupUse(spotAt(root, "app/models/user.rb", 3, later, "invalid"));
    CHECK(next.path == QLatin1String("app/services/check.rb")
          && (next.signature.contains(QLatin1String("CODES[:invalid]"))
              || next.signature.contains(QLatin1String("CODES.dig(:invalid)"))));
}

void testHashQuiet(const QString &root)
{
    const QString hash = QStringLiteral("    { missing: 1 }");
    const LangSpot spot = spotAt(root, "app/models/order.rb", 6, hash, "missing");
    CHECK(!lookupDef(spot).found() && !lookupUse(spot).found());
}

void testHashSpan()
{
    const LangTune *tune = langTune(Lang::Ruby);
    CHECK(tune->name(QStringLiteral("  missing: 'U1',"), 2, 9, SynKind::Variable) == QLatin1String("missing"));
}

} // namespace

int rubyHashTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    CHECK(putHash(dir.path()));
    warmLang(dir.path());
    testHashSpan();
    testHashRead(dir.path());
    testHashUse(dir.path());
    testHashQuiet(dir.path());
    testHashPlain(dir.path());
    return g_fails;
}
