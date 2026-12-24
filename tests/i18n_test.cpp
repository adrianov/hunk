// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "I18nKey.hpp"

#include <QDebug>
#include <QDir>
#include <QFile>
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

bool writeAt(const QString &path, const QString &text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(text.toUtf8()) >= 0;
}

const QString kRu =
    "ru:\n"
    "  errors:\n"
    "    certificates_check_unavailable_message: Не удалось проверить сертификаты для оплаты. Повторите попытку позже.\n"
    "    quoted: \"Строка с \\\"кавычками\\\"\"\n"
    "    multi: |\n"
    "      Первая строка\n"
    "      Вторая строка\n"
    "    comment: значение # пояснение\n";

const QString kUi =
    "ru:\n"
    "  errors:\n"
    "    certificates_check_unavailable_message: переопределённое сообщение\n";

const QString kEn =
    "en:\n"
    "  errors:\n"
    "    only_english: english text\n";

void writeLocales(const QString &root, bool override_)
{
    QDir dir(root);
    dir.mkpath(QStringLiteral("config/locales"));
    writeAt(dir.filePath(QStringLiteral("config/locales/ru.yml")), kRu);
    writeAt(dir.filePath(QStringLiteral("config/locales/en.yml")), kEn);
    writeAt(dir.filePath(QStringLiteral("config/application.rb")),
            QStringLiteral("module Dummy\n  config.i18n.default_locale = :ru\nend\n"));
    if (override_)
        writeAt(dir.filePath(QStringLiteral("config/locales/ui.ru.yml")), kUi);
}

const QString kLine = QStringLiteral("CERTIFICATE = I18n.t('errors.certificates_check_unavailable_message')");

void testKeyInside()
{
    const int open = kLine.indexOf(QLatin1Char('\''));
    const QString key = QStringLiteral("errors.certificates_check_unavailable_message");
    CHECK(i18nKeyAt(kLine, open + 5) == key);
    CHECK(i18nKeyAt(kLine, kLine.lastIndexOf(QLatin1Char('\''))) == key);
}

void testKeyOutside()
{
    const int open = kLine.indexOf(QLatin1Char('\''));
    CHECK(i18nKeyAt(kLine, open - 1).isEmpty());
    CHECK(i18nKeyAt(kLine, 0).isEmpty());
    CHECK(i18nKeyAt(kLine, kLine.size() - 1).isEmpty());
}

void testKeyQuoteAndTranslate()
{
    CHECK(i18nKeyAt(QStringLiteral("I18n.translate(\"errors.big\")"), 16) == QLatin1String("errors.big"));
    CHECK(i18nKeyAt(QStringLiteral("I18n.t (\"errors.big\")"), 10) == QLatin1String("errors.big"));
    CHECK(i18nKeyAt(QStringLiteral("I18n.t :'errors.big'"), 10) == QLatin1String("errors.big"));
    CHECK(i18nKeyAt(QStringLiteral("I18n.t :errors.big"), 10) == QLatin1String("errors.big"));
}

void testKeyCallsPerLine()
{
    const QString line = QStringLiteral("v = I18n.t('a.b'); w = I18n.t('c.d')");
    CHECK(i18nKeyAt(line, 12) == QLatin1String("a.b"));
    CHECK(i18nKeyAt(line, 30) == QLatin1String("c.d"));
    CHECK(i18nKeyAt(line, 21).isEmpty());
}

void testKeyMissShapes()
{
    CHECK(i18nKeyAt(QStringLiteral("I18n.t(%w[not a key])"), 8).isEmpty());
    CHECK(i18nKeyAt(QStringLiteral("MyI18n.t('a.b')"), 11).isEmpty());
    CHECK(i18nKeyAt(QStringLiteral("t 'not.i18n'"), 5).isEmpty());
}

void testKeyMissOther()
{
    CHECK(i18nKeyAt(QStringLiteral("I18n.t variable"), 8).isEmpty());
    CHECK(i18nKeyAt(QStringLiteral("I18n.t('a.b') plain tail"), 20).isEmpty());
}

void testResolveBase(const QString &root)
{
    const I18nDef base = i18nDef(root, QStringLiteral("errors.certificates_check_unavailable_message"));
    CHECK(base.found() && base.path == QLatin1String("config/locales/ru.yml") && base.line == 3);
    CHECK(base.text == QStringLiteral("Не удалось проверить сертификаты для оплаты. Повторите попытку позже."));
}

void testResolveScalarShapes(const QString &root)
{
    const I18nDef quoted = i18nDef(root, QStringLiteral("errors.quoted"));
    CHECK(quoted.line == 4 && quoted.text == QStringLiteral("Строка с \"кавычками\""));
    const I18nDef comment = i18nDef(root, QStringLiteral("errors.comment"));
    CHECK(comment.line == 8 && comment.text == QStringLiteral("значение"));
}

void testResolveBlockScalar(const QString &root)
{
    const I18nDef multi = i18nDef(root, QStringLiteral("errors.multi"));
    CHECK(multi.line == 5);
    CHECK(multi.text == QStringLiteral("Первая строка\nВторая строка"));
}

void testResolveLocaleFallback(const QString &root)
{
    const I18nDef english = i18nDef(root, QStringLiteral("errors.only_english"));
    CHECK(english.found() && english.path == QLatin1String("config/locales/en.yml"));
    CHECK(english.text == QLatin1String("english text"));
}

void testResolveKeyMiss(const QString &root)
{
    CHECK(!i18nDef(root, QStringLiteral("errors.missing_key")).found());
    CHECK(!i18nDef(root, QStringLiteral("")).found());
}

void testResolveRootMiss(const QString &root)
{
    CHECK(!i18nDef(QString(), QStringLiteral("errors.quoted")).found());
    CHECK(!i18nDef(QStringLiteral("/nonexistent/root"), QStringLiteral("errors.quoted")).found());
}

void testResolveOverride(const QString &root)
{
    const I18nDef tip = i18nDef(root, QStringLiteral("errors.certificates_check_unavailable_message"));
    CHECK(tip.path == QLatin1String("config/locales/ui.ru.yml") && tip.line == 3);
    CHECK(tip.text == QStringLiteral("переопределённое сообщение"));
}

// A saved locale file reaches the resolution once the reload dropped the snapshot.
void testResolveForget(const QString &root)
{
    const I18nDef before = i18nDef(root, QStringLiteral("errors.quoted"));
    CHECK(before.text == QStringLiteral("Строка с \"кавычками\""));
    CHECK(writeAt(root + QStringLiteral("/config/locales/ru.yml"),
                  QStringLiteral("ru:\n  errors:\n    quoted: переписано\n")));
    i18nForget(root);
    const I18nDef after = i18nDef(root, QStringLiteral("errors.quoted"));
    CHECK(after.found() && after.text == QStringLiteral("переписано") && after.line == 3);
}

} // namespace

void runKeyTests()
{
    testKeyInside();
    testKeyOutside();
    testKeyQuoteAndTranslate();
    testKeyCallsPerLine();
    testKeyMissShapes();
    testKeyMissOther();
}

void runResolveTests(const QString &root)
{
    testResolveBase(root);
    testResolveScalarShapes(root);
    testResolveBlockScalar(root);
    testResolveLocaleFallback(root);
    testResolveKeyMiss(root);
    testResolveRootMiss(root);
    testResolveForget(root);
}

int i18nTests()
{
    QTemporaryDir plain;
    CHECK(plain.isValid());
    writeLocales(plain.path(), false);
    runKeyTests();
    runResolveTests(plain.path());

    QTemporaryDir override_;
    CHECK(override_.isValid());
    writeLocales(override_.path(), true);
    testResolveOverride(override_.path());

    return g_fails;
}
