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

} // namespace

int rubyViewTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString root = dir.path();
    CHECK(putFile(root, "app/helpers/currency_helper.rb", "def currency_format(amount)\n  amount\nend\n")
          && putFile(root, "app/decorators/deposit_decorator.rb", "def currency_format(amount)\n  amount\nend\n")
          && putFile(root, "app/decorators/withdraw_decorator.rb", "def currency_format(amount)\n  amount\nend\n")
          && putFile(root, "app/views/notifiers/body.app", "<%= currency_format(volume, volume_precision) %>\n"));
    warmLang(root);
    CHECK(lookupDef(defSpot(root, QStringLiteral("app/views/notifiers/body.app"), 1, 0,
                            QStringLiteral("currency_format"), {}))
              .path
          == QLatin1String("app/helpers/currency_helper.rb"));
    return g_fails;
}
