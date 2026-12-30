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

QString mailOf(const QString &who)
{
    return who.toLower() + QStringLiteral("@example.com");
}

QStringList commitArgs(const QString &who, const QString &when, const QString &message)
{
    QStringList args{QStringLiteral("-c"), QStringLiteral("user.name=") + who, QStringLiteral("-c"),
                     QStringLiteral("user.email=") + mailOf(who), QStringLiteral("commit")};
    if (!when.isEmpty())
        args << QStringLiteral("--date") << when;
    args << QStringLiteral("-m") << message;
    return args;
}

bool commitAs(const QString &root, const QString &path, const QString &text, const QString &who, const QString &when,
              const QString &message)
{
    return writeAt(QDir(root).filePath(path), text) && run(root, {QStringLiteral("add"), path})
        && run(root, commitArgs(who, when, message));
}

FileDiff namedFile(const QString &path)
{
    FileDiff file;
    file.oldPath = path;
    file.newPath = path;
    return file;
}

FileDiff addedFile(const QString &path)
{
    FileDiff file = namedFile(path);
    file.added = true;
    return file;
}

QString lifeStamp(const char *who, const char *mail, const char *when)
{
    QString log = QLatin1String(who);
    log += QChar(0);
    log += QLatin1String(mail);
    log += QChar(0);
    log += QLatin1String(when);
    log += QLatin1Char('\n');
    return log;
}

void checkWho(const FileDiff &file, const char *createdBy, const char *createdMail, const char *editedBy,
              const char *editedMail)
{
    CHECK(file.createdBy == QLatin1String(createdBy) && file.createdMail == QLatin1String(createdMail)
          && file.editedBy == QLatin1String(editedBy) && file.editedMail == QLatin1String(editedMail));
}

void checkParse()
{
    const FileLife life = parseLife(lifeStamp("Bob", "bob@example.com", "200")
                                    + lifeStamp("Ann", "ann@example.com", "100"));
    CHECK(life.editedBy == QLatin1String("Bob") && life.editedMail == QLatin1String("bob@example.com")
          && life.editedAt == 200000 && life.createdBy == QLatin1String("Ann")
          && life.createdMail == QLatin1String("ann@example.com") && life.createdAt == 100000);
}

bool makeHistory(const QString &root)
{
    return initRepo(root)
        && commitAs(root, QStringLiteral("a.cpp"), QStringLiteral("int x = 1;\n"), QStringLiteral("Ann"),
                    QStringLiteral("2020-01-02T03:04:05"), QStringLiteral("add a"))
        && commitAs(root, QStringLiteral("a.cpp"), QStringLiteral("int x = 2;\n"), QStringLiteral("Bob"),
                    QStringLiteral("2021-02-03T04:05:06"), QStringLiteral("change a"));
}

FileDiff loadedLife(const QString &root, FileDiff file, const QString &left, const QString &right)
{
    DiffDoc doc;
    doc.files.append(file);
    seedModified(&doc, root);
    fillLife(&doc, root, left, right);
    return doc.files.constFirst();
}

void checkHistory(const QString &root)
{
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("a.cpp")), QStringLiteral("HEAD"),
                                     QStringLiteral("HEAD"));
    checkWho(file, "Ann", "ann@example.com", "Bob", "bob@example.com");
    CHECK(file.createdAt > 0 && file.editedAt > file.createdAt);
}

bool renameFile(const QString &root)
{
    return run(root, {QStringLiteral("mv"), QStringLiteral("a.cpp"), QStringLiteral("b.cpp")})
        && run(root, commitArgs(QStringLiteral("Cara"), QStringLiteral("2022-03-04T05:06:07"),
                                QStringLiteral("rename a")));
}

void checkRename(const QString &root)
{
    CHECK(renameFile(root));
    FileDiff file;
    file.oldPath = QStringLiteral("a.cpp");
    file.newPath = QStringLiteral("b.cpp");
    const FileDiff got = loadedLife(root, file, QStringLiteral("HEAD"), QStringLiteral("HEAD"));
    checkWho(got, "Ann", "ann@example.com", "Cara", "cara@example.com");
}

void checkDirty(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("b.cpp")), QStringLiteral("int x = 3;\n")));
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("b.cpp")), QStringLiteral("HEAD"), QString());
    checkWho(file, "Ann", "ann@example.com", "Test", "test@example.com");
    CHECK(file.editedAt == file.modified);
}

void checkStaged(const QString &root)
{
    CHECK(run(root, {QStringLiteral("add"), QStringLiteral("b.cpp")}));
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("b.cpp")), QStringLiteral("HEAD"),
                                     QStringLiteral(":"));
    checkWho(file, "Ann", "ann@example.com", "Test", "test@example.com");
    CHECK(file.editedAt == file.modified);
}

void checkShortRev(const QString &root)
{
    const QString rev = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--short"), QStringLiteral("HEAD")})
                            .out.trimmed();
    const FileDiff file = loadedLife(root, namedFile(QStringLiteral("b.cpp")), QStringLiteral("HEAD"), rev);
    checkWho(file, "Ann", "ann@example.com", "Cara", "cara@example.com");
}

FileDiff livedFile()
{
    FileDiff file = namedFile(QStringLiteral("b.cpp"));
    file.createdBy = QStringLiteral("Ann");
    file.createdMail = QStringLiteral("ann@example.com");
    file.createdAt = 1000;
    file.editedBy = QStringLiteral("Bob");
    file.editedMail = QStringLiteral("bob@example.com");
    file.editedAt = 2000;
    return file;
}

void seedCopyLife(DiffDoc *from, DiffDoc *into)
{
    from->files.append(livedFile());
    into->files.append(namedFile(QStringLiteral("other.cpp")));
    into->files.append(namedFile(QStringLiteral("b.cpp")));
}

void checkCopyLife()
{
    DiffDoc from;
    DiffDoc into;
    seedCopyLife(&from, &into);
    copyLife(&into, from);
    CHECK(into.files.constFirst().createdBy.isEmpty());
    checkWho(into.files.constLast(), "Ann", "ann@example.com", "Bob", "bob@example.com");
}

void checkFresh(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("c.cpp")), QStringLiteral("int y = 1;\n")));
    const FileDiff got = loadedLife(root, addedFile(QStringLiteral("c.cpp")), QStringLiteral("HEAD"), QString());
    checkWho(got, "Test", "test@example.com", "Test", "test@example.com");
    CHECK(got.createdAt == got.modified);
}

bool removePath(const QString &root, const QString &path)
{
    return run(root, {QStringLiteral("checkout"), QStringLiteral("--"), path})
        && run(root, {QStringLiteral("rm"), QStringLiteral("-f"), path});
}

bool dropFile(const QString &root)
{
    return removePath(root, QStringLiteral("b.cpp"))
        && run(root, commitArgs(QStringLiteral("Dan"), QString(), QStringLiteral("drop b")));
}

void checkGone(const QString &root)
{
    CHECK(dropFile(root));
    FileDiff file;
    file.oldPath = QStringLiteral("b.cpp");
    file.newPath = QStringLiteral("/dev/null");
    file.removed = true;
    const FileDiff got = loadedLife(root, file, QStringLiteral("HEAD~1"), QStringLiteral("HEAD"));
    checkWho(got, "Ann", "ann@example.com", "Cara", "cara@example.com");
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
