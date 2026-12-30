// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"
#include "LangTune.hpp"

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

bool writeAt(const QString &path, const QByteArray &text)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(text) >= 0;
}

void writeTree(const QString &root)
{
    const QDir dir(root);
    writeAt(dir.filePath(QStringLiteral("app/models/user.rb")), "class User\nend\n");
    writeAt(dir.filePath(QStringLiteral("app/models/user_service.rb")), "class UserService\nend\n");
    writeAt(dir.filePath(QStringLiteral("vendor/skip.rb")), "class User\nend\n");
    writeAt(dir.filePath(QStringLiteral("notes.md")), "see user later\n");
    QByteArray binary("User");
    binary.append('\0');
    writeAt(dir.filePath(QStringLiteral("blob.bin")), binary);
}

void checkHas(const QStringList &paths, const char *path, bool want)
{
    CHECK(paths.contains(QLatin1String(path)) == want);
}

} // namespace

void checkFind(const QString &root)
{
    const QStringList words = langFind(root, {QStringLiteral("User")}, true, false);
    checkHas(words, "app/models/user.rb", true);
    checkHas(words, "app/models/user_service.rb", false);
    checkHas(words, "vendor/skip.rb", false);
    checkHas(words, "blob.bin", false);
    const QStringList folded = langFind(root, {QStringLiteral("USER")}, false, true);
    checkHas(folded, "app/models/user.rb", true);
    checkHas(folded, "notes.md", true);
    QStringList hits;
    CHECK(workHits(root, {QStringLiteral("User")}, &hits));
    checkHas(hits, "app/models/user.rb", true);
}

int findTests()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    writeTree(dir.path());
    forgetLang();
    checkFind(dir.path());
    checkHas(langFindFiles(dir.path(), {QStringLiteral("vendor/skip.rb")}, {QStringLiteral("USER")}, false, true),
             "vendor/skip.rb", true);
    return g_fails;
}
