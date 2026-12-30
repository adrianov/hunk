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

int nameAt(const char *line, const char *part)
{
    return QString::fromUtf8(line).indexOf(QLatin1String(part));
}

LangDef lookupAt(const QString &root, const char *path, int line, const char *text, const char *name)
{
    return lookupDef(defSpot(root, QLatin1String(path), line, nameAt(text, name), QLatin1String(name)));
}

const char *kForm = "<%= form_for :user, url: { action: 'create' }, html: { multipart: true } do |f| %>\n";
const char *kArb = "active_admin_form_for :user, url: { action: :create } do |f|\n";
const char *kTag = "<%= form_tag action: :update %>\n";
const char *kSplit = "        action: 'create'\n";
const char *kLink = "link_to 'Save', action: 'create'\n";
const char *kPerm = "role.permissions.create!(resource: 'User', action: 'read')\n";

bool seedHelpers(const QString &root)
{
    return putFile(root, "app/helpers/currency_helper.rb", "def currency_format(amount)\n  amount\nend\n")
        && putFile(root, "app/decorators/order_decorator.rb", "def currency_format(amount)\n  amount\nend\n")
        && putFile(root, "app/decorators/item_decorator.rb", "def currency_format(amount)\n  amount\nend\n")
        && putFile(root, "app/views/notifiers/body.app", "<%= currency_format(volume, digits) %>\n")
        && putFile(root, "app/helpers/users_helper.rb", "def create\n  1\nend\n\ndef update\n  1\nend\n");
}

bool seedViews(const QString &root)
{
    return seedHelpers(root)
        && putFile(root, "app/admin/users.rb",
                   "ActiveAdmin.register User do\n  collection_action :create, method: :post do\n    1\n  end\nend\n")
        && putFile(root, "app/controllers/users_controller.rb",
                   "class UsersController\n  def update\n    1\n  end\nend\n")
        && putFile(root, "app/views/users/new.html.erb", kForm)
        && putFile(root, "app/views/users/edit.html.erb", kTag)
        && putFile(root, "app/views/users/form.html.erb",
                   "<%= form_for :user,\n      url: {\n        action: 'create'\n      } %>\n")
        && putFile(root, "app/admin/posts.rb", kLink)
        && putFile(root, "app/views/admin/users/_form.arb", kArb)
        && putFile(root, "app/models/role.rb", kPerm);
}

void testHelper(const QString &root)
{
    CHECK(lookupDef(defSpot(root, QStringLiteral("app/views/notifiers/body.app"), 1, 0,
                            QStringLiteral("currency_format"), {}))
              .path
          == QLatin1String("app/helpers/currency_helper.rb"));
}

void testFormQuote(const QString &root)
{
    const LangDef def = lookupAt(root, "app/views/users/new.html.erb", 1, kForm, "create");
    CHECK(def.path == QLatin1String("app/admin/users.rb") && def.line == 2
          && def.signature.contains(QLatin1String("collection_action")));
    CHECK(rubyActionQuote(root, QStringLiteral("app/views/users/new.html.erb"), 1, nameAt(kForm, "create"),
                          QLatin1String(kForm))
          == QLatin1String("create"));
}

void testFormSymbol(const QString &root)
{
    const LangDef def = lookupAt(root, "app/views/users/edit.html.erb", 1, kTag, "update");
    CHECK(def.path == QLatin1String("app/controllers/users_controller.rb") && def.line == 2);
}

void testFormSplit(const QString &root)
{
    const LangDef def = lookupAt(root, "app/views/users/form.html.erb", 3, kSplit, "create");
    CHECK(def.path == QLatin1String("app/admin/users.rb") && def.line == 2);
}

void testFormLink(const QString &root)
{
    const LangDef def = lookupAt(root, "app/admin/posts.rb", 1, kLink, "create");
    CHECK(def.path == QLatin1String("app/admin/users.rb") && def.line == 2);
}

void testFormArb(const QString &root)
{
    const LangDef def = lookupAt(root, "app/views/admin/users/_form.arb", 1, kArb, "create");
    CHECK(def.path == QLatin1String("app/admin/users.rb") && def.line == 2);
}

void testFormQuiet(const QString &root)
{
    CHECK(rubyActionQuote(root, QStringLiteral("app/models/role.rb"), 1, nameAt(kPerm, "read"), QLatin1String(kPerm))
              .isEmpty());
    CHECK(rubyActionQuote(root, QStringLiteral("app/views/users/new.html.erb"), 1, nameAt(kForm, "action"),
                          QLatin1String(kForm))
              .isEmpty());
}

} // namespace

int rubyViewTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(seedViews(root));
    warmLang(root);
    testHelper(root);
    testFormQuote(root);
    testFormSymbol(root);
    testFormSplit(root);
    testFormLink(root);
    testFormArb(root);
    testFormQuiet(root);
    return g_fails;
}
