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

bool seedRepo(const QString &root)
{
    return putFile(root, "env.example",
                   "# keep images\nPRODUCT_IMAGE_RETENTION_HOURS=48\nUNUSED_ENV_KEY=1\n")
        && putFile(root, ".env", "DIXY_API_TOKEN=token\n")
        && putFile(root, "app/models/image.rb",
                   "class Image\n"
                   "  OTHER_ENV = 'PRODUCT_IMAGE_RETENTION_HOURS'\n"
                   "  # ENV near 'PRODUCT_IMAGE_RETENTION_HOURS' is not a read\n"
                   "  ENV.fetch('PRODUCT_IMAGE_RETENTION_HOURS', 48).to_i\n"
                   "end\n")
        && putFile(root, "app/services/auth.rb", "token = ENV['DIXY_API_TOKEN']\n")
        && putFile(root, "app/notes.rb", "# mentions PRODUCT_IMAGE_RETENTION_HOURS only\n");
}

void testEnvFetch(const QString &root)
{
    const LangDef def = lookupDef(spotAt(root, "env.example", 2, "PRODUCT_IMAGE_RETENTION_HOURS"));
    CHECK(def.path == QLatin1String("app/models/image.rb"));
    CHECK(def.line == 4);
    CHECK(def.signature.contains(QLatin1String("ENV.fetch('PRODUCT_IMAGE_RETENTION_HOURS'")));
}

void testEnvIndex(const QString &root)
{
    const LangDef def = lookupDef(spotAt(root, ".env", 1, "DIXY_API_TOKEN"));
    CHECK(def.path == QLatin1String("app/services/auth.rb"));
    CHECK(def.line == 1);
    CHECK(def.signature.contains(QLatin1String("ENV['DIXY_API_TOKEN']")));
}

void testEnvQuiet(const QString &root)
{
    CHECK(!lookupDef(spotAt(root, "env.example", 3, "UNUSED_ENV_KEY")).found());
}

} // namespace

int envNavTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    CHECK(seedRepo(dir.path()));
    warmLang(dir.path());
    testEnvFetch(dir.path());
    testEnvIndex(dir.path());
    testEnvQuiet(dir.path());
    return g_fails;
}
