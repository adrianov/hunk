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

LangDef at(const QString &root, const char *path, const char *name, const char *receiver)
{
    LangSpot spot;
    spot.root = root;
    spot.path = QLatin1String(path);
    spot.name = QLatin1String(name);
    spot.receiver = QLatin1String(receiver);
    return lookupDef(spot);
}

void putIvar(const QString &root)
{
    CHECK(putFile(root, "app/api/api_v1/helpers.rb", "def set_raven_context\n  1\nend\n")
        && putFile(root, "app/api/api_v2/helpers.rb", "def set_raven_context\n  2\nend\n")
        && putFile(root, "app/api/api_v1/access.rb", "@api.set_raven_context\n")
        && putFile(root, "app/models/exchanger.rb", "class Exchanger\n  def store_leg_quantity!\n  end\nend\n")
        && putFile(root, "app/job.rb", "@exchanger.store_leg_quantity!\n"));
}

void checkIvar(const QString &root)
{
    CHECK(at(root, "app/api/api_v1/access.rb", "set_raven_context", "@api").path
          == QLatin1String("app/api/api_v1/helpers.rb"));
    CHECK(!at(root, "app/api/api_v1/access.rb", "set_raven_context", "api").found());
    CHECK(at(root, "app/job.rb", "store_leg_quantity!", "@exchanger").path.endsWith(QLatin1String("exchanger.rb")));
}

} // namespace

int rubyIvarTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    putIvar(dir.path());
    warmLang(dir.path());
    checkIvar(dir.path());
    return g_fails;
}
