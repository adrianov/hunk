// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"
#include "GitLife.hpp"
#include "GitDetail.hpp"

#include <QCoreApplication>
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

bool run(const QString &root, const QStringList &args)
{
    return runGit(root, args).code == 0;
}

bool writeAt(const QString &path, const QString &text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(text.toUtf8()) >= 0;
}

bool initRepo(const QString &root)
{
    return run(root, {QStringLiteral("init"), QStringLiteral("-b"), QStringLiteral("main")})
        && run(root, {QStringLiteral("config"), QStringLiteral("user.email"), QStringLiteral("test@example.com")})
        && run(root, {QStringLiteral("config"), QStringLiteral("user.name"), QStringLiteral("Test")});
}

bool commitAs(const QString &root, const QString &path, const QString &text, const QString &who, const QString &when,
              const QString &message)
{
    return writeAt(QDir(root).filePath(path), text) && run(root, {QStringLiteral("add"), path})
        && run(root, {QStringLiteral("-c"), QStringLiteral("user.name=") + who, QStringLiteral("commit"),
                      QStringLiteral("--date"), when, QStringLiteral("-m"), message});
}

FileDiff namedFile(const QString &path)
{
    FileDiff file;
    file.oldPath = path;
    file.newPath = path;
    return file;
}

void checkParse()
{
    QString log = QStringLiteral("Bob");
    log += QChar(0);
    log += QStringLiteral("200\nAnn");
    log += QChar(0);
    log += QStringLiteral("100\n");
    const FileLife life = parseLife(log);
    CHECK(life.editedBy == QLatin1String("Bob"));
    CHECK(life.editedAt == 200000);
    CHECK(life.createdBy == QLatin1String("Ann"));
    CHECK(life.createdAt == 100000);
}

bool makeHistory(const QString &root)
{
    return initRepo(root)
        && commitAs(root, QStringLiteral("a.cpp"), QStringLiteral("int x = 1;\n"), QStringLiteral("Ann"),
                    QStringLiteral("2020-01-02T03:04:05"), QStringLiteral("add a"))
        && commitAs(root, QStringLiteral("a.cpp"), QStringLiteral("int x = 2;\n"), QStringLiteral("Bob"),
                    QStringLiteral("2021-02-03T04:05:06"), QStringLiteral("change a"));
}

QSet<QString> repoDirty(const QString &root, const QString &right)
{
    const QString status = runGit(root, {QStringLiteral("status"), QStringLiteral("--porcelain"), QStringLiteral("-uno")}).out;
    QStringList fresh;
    if (right.isEmpty()) {
        fresh = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-o"), QStringLiteral("--exclude-standard"),
                              QStringLiteral("-z")})
                    .out.split(QChar(u'\0'), Qt::SkipEmptyParts);
    }
    return lifeDirty(status, fresh, right == QLatin1String(":"));
}

FileDiff loadedLife(const QString &root, FileDiff file, const QString &left, const QString &right)
{
    DiffDoc doc;
    doc.files.append(file);
    seedModified(&doc, root);
    fillLife(&doc, root, left, right, {}, {}, repoDirty(root, right));
    return doc.files.constFirst();
}

void checkHistory(const QString &root)
{
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("a.cpp")), QStringLiteral("HEAD"),
                                     QStringLiteral("HEAD"));
    CHECK(file.createdBy == QLatin1String("Ann"));
    CHECK(file.editedBy == QLatin1String("Bob"));
    CHECK(file.createdAt > 0 && file.editedAt > file.createdAt);
}

bool renameFile(const QString &root)
{
    return run(root, {QStringLiteral("mv"), QStringLiteral("a.cpp"), QStringLiteral("b.cpp")})
        && run(root, {QStringLiteral("-c"), QStringLiteral("user.name=Cara"), QStringLiteral("commit"),
                      QStringLiteral("--date"), QStringLiteral("2022-03-04T05:06:07"), QStringLiteral("-m"),
                      QStringLiteral("rename a")});
}

void checkRename(const QString &root)
{
    CHECK(renameFile(root));
    FileDiff file;
    file.oldPath = QStringLiteral("a.cpp");
    file.newPath = QStringLiteral("b.cpp");
    const FileDiff got = loadedLife(root, file, QStringLiteral("HEAD"), QStringLiteral("HEAD"));
    CHECK(got.createdBy == QLatin1String("Ann"));
    CHECK(got.editedBy == QLatin1String("Cara"));
}

void checkDirty(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("b.cpp")), QStringLiteral("int x = 3;\n")));
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("b.cpp")), QStringLiteral("HEAD"), QString());
    CHECK(file.createdBy == QLatin1String("Ann"));
    CHECK(file.editedBy == QLatin1String("Test"));
    CHECK(file.editedAt == file.modified);
}

void checkStaged(const QString &root)
{
    CHECK(run(root, {QStringLiteral("add"), QStringLiteral("b.cpp")}));
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("b.cpp")), QStringLiteral("HEAD"),
                                     QStringLiteral(":"));
    CHECK(file.createdBy == QLatin1String("Ann"));
    CHECK(file.editedBy == QLatin1String("Test"));
    CHECK(file.editedAt == file.modified);
}

void checkShortRev(const QString &root)
{
    const QString rev = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--short"), QStringLiteral("HEAD")})
                            .out.trimmed();
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("b.cpp")), QStringLiteral("HEAD"), rev);
    CHECK(file.createdBy == QLatin1String("Ann"));
    CHECK(file.editedBy == QLatin1String("Cara"));
}

FileDiff livedFile()
{
    FileDiff file = namedFile(QStringLiteral("b.cpp"));
    file.createdBy = QStringLiteral("Ann");
    file.createdAt = 1000;
    file.editedBy = QStringLiteral("Bob");
    file.editedAt = 2000;
    return file;
}

void checkCopyLife()
{
    DiffDoc from;
    from.files.append(livedFile());
    DiffDoc into;
    into.files.append(namedFile(QStringLiteral("other.cpp")));
    into.files.append(namedFile(QStringLiteral("b.cpp")));
    copyLife(&into, from);
    CHECK(into.files.at(0).createdBy.isEmpty() && into.files.at(1).createdBy == QLatin1String("Ann")
          && into.files.at(1).editedBy == QLatin1String("Bob"));
}

void checkFresh(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("c.cpp")), QStringLiteral("int y = 1;\n")));
    FileDiff file = namedFile(QStringLiteral("c.cpp"));
    file.added = true;
    const FileDiff got = loadedLife(root, file, QStringLiteral("HEAD"), QString());
    CHECK(got.createdBy == QLatin1String("Test"));
    CHECK(got.editedBy == QLatin1String("Test"));
    CHECK(got.createdAt == got.modified);
}

bool dropFile(const QString &root)
{
    return run(root, {QStringLiteral("checkout"), QStringLiteral("--"), QStringLiteral("b.cpp")})
        && run(root, {QStringLiteral("rm"), QStringLiteral("-f"), QStringLiteral("b.cpp")})
        && run(root, {QStringLiteral("-c"), QStringLiteral("user.name=Dan"), QStringLiteral("commit"),
                      QStringLiteral("-m"), QStringLiteral("drop b")});
}

void checkGone(const QString &root)
{
    CHECK(dropFile(root));
    FileDiff file;
    file.oldPath = QStringLiteral("b.cpp");
    file.newPath = QStringLiteral("/dev/null");
    file.removed = true;
    const FileDiff got = loadedLife(root, file, QStringLiteral("HEAD~1"), QStringLiteral("HEAD"));
    CHECK(got.createdBy == QLatin1String("Ann"));
    CHECK(got.editedBy == QLatin1String("Cara"));
}

void checkCases(const QString &root)
{
    checkHistory(root);
    checkRename(root);
    checkShortRev(root);
    checkDirty(root);
    checkStaged(root);
    checkFresh(root);
    checkGone(root);
}

void checkLife()
{
    checkParse();
    checkCopyLife();
    QTemporaryDir dir;
    CHECK(dir.isValid() && makeHistory(dir.path()));
    if (dir.isValid())
        checkCases(dir.path());
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    checkLife();
    if (g_fails)
        qCritical() << g_fails << "failures";
    Q_UNUSED(app);
    return g_fails;
}
