// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffParse.hpp"
#include "DiffRevert.hpp"
#include "GitDetail.hpp"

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
    const GitCmd cmd = runGit(root, args);
    if (cmd.code == 0)
        return true;
    qCritical().noquote() << args.join(QLatin1Char(' ')) << cmd.err;
    return false;
}

bool writeAt(const QString &path, const QString &text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(text.toUtf8()) >= 0;
}

bool commitFile(const QString &root, const QString &text, const QString &message, const char *when)
{
    const QString path = QDir(root).filePath(QStringLiteral("a.txt"));
    if (!writeAt(path, text) || !run(root, {QStringLiteral("add"), QStringLiteral("a.txt")}))
        return false;
    if (when) {
        qputenv("GIT_AUTHOR_DATE", when);
        qputenv("GIT_COMMITTER_DATE", when);
    }
    const bool ok = run(root, {QStringLiteral("commit"), QStringLiteral("-m"), message});
    if (when) {
        qunsetenv("GIT_AUTHOR_DATE");
        qunsetenv("GIT_COMMITTER_DATE");
    }
    return ok;
}

bool initRepo(const QString &root)
{
    return QDir().mkpath(root) && run(root, {QStringLiteral("init"), QStringLiteral("-b"), QStringLiteral("main")})
        && run(root, {QStringLiteral("config"), QStringLiteral("user.email"), QStringLiteral("test@example.com")})
        && run(root, {QStringLiteral("config"), QStringLiteral("user.name"), QStringLiteral("Test")});
}

bool commitText(const QString &root, const char *text, const char *message, const char *when)
{
    return commitFile(root, QString::fromUtf8(text), QString::fromUtf8(message), when);
}

void expectMode(const char *branch, DiffMode from, bool pick, const QString &root, DiffMode want)
{
    CHECK(settleMode(QString::fromUtf8(branch), from, pick, root) == want);
}

QString fullRev(const QString &root, const QString &rev)
{
    return runGit(root, {QStringLiteral("rev-parse"), rev}).out.trimmed();
}

bool sameCommit(const QString &root, const QString &left, const char *right)
{
    const QString other = fullRev(root, QString::fromUtf8(right));
    return !other.isEmpty() && fullRev(root, left) == other;
}

QString headShort(const QString &root)
{
    return runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--short"), QStringLiteral("HEAD")}).out.trimmed();
}

GitResult fillHead(const QString &root, QStringList *args)
{
    GitResult result;
    result.root = root;
    result.branch = QStringLiteral("main");
    *args = {QStringLiteral("diff"), QStringLiteral("--no-prefix")};
    fillToday(result, headShort(root), args);
    return result;
}

bool diffHas(const QString &root, const QStringList &args, const char *text)
{
    const GitCmd diff = runGit(root, args);
    return diff.code == 0 && diff.out.contains(QString::fromUtf8(text));
}

void checkKept(const QString &root)
{
    expectMode("feature", DiffMode::MergeRequest, true, root, DiffMode::MergeRequest);
    expectMode("HEAD", DiffMode::MergeRequest, true, root, DiffMode::MergeRequest);
    expectMode("main", DiffMode::Uncommitted, false, root, DiffMode::Uncommitted);
}

void checkHome(const QString &root, DiffMode want)
{
    expectMode("main", DiffMode::MergeRequest, true, root, want);
    expectMode("master", DiffMode::MergeRequest, true, root, want);
}

void checkOldDiff(const QString &root)
{
    QStringList args;
    const GitResult result = fillHead(root, &args);
    CHECK(sameCommit(root, result.leftRev, "HEAD"));
    CHECK(result.worktree);
    CHECK(result.rightRev.isEmpty());
    CHECK(result.leftLabel == QLatin1String("main"));
    CHECK(result.rightLabel == QLatin1String("main"));
}

void checkOldWip(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("a.txt")), QStringLiteral("base\nwip\n")));
    QStringList args;
    fillHead(root, &args);
    CHECK(diffHas(root, args, "wip"));
    CHECK(run(root, {QStringLiteral("checkout"), QStringLiteral("--"), QStringLiteral("a.txt")}));
}

void checkTodayDiff(const QString &root)
{
    QStringList args;
    const GitResult result = fillHead(root, &args);
    CHECK(sameCommit(root, result.leftRev, "HEAD~1"));
    CHECK(result.worktree);
    CHECK(result.rightRev.isEmpty());
    CHECK(result.leftLabel == QLatin1String("main~1"));
    CHECK(result.rightLabel == QLatin1String("main"));
    CHECK(diffHas(root, args, "today-line"));
}

void checkTodayWip(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("a.txt")), QStringLiteral("base\ntoday-line\nwip\n")));
    QStringList args;
    fillHead(root, &args);
    CHECK(diffHas(root, args, "today-line"));
    CHECK(diffHas(root, args, "wip"));
    CHECK(run(root, {QStringLiteral("checkout"), QStringLiteral("--"), QStringLiteral("a.txt")}));
}

bool haveOrigin(const QString &root)
{
    if (runGit(root, {QStringLiteral("remote")}).out.split(QLatin1Char('\n')).contains(QLatin1String("origin")))
        return true;
    return run(root, {QStringLiteral("remote"), QStringLiteral("add"), QStringLiteral("origin"), root});
}

bool pointOrigin(const QString &root, const char *rev)
{
    return haveOrigin(root)
        && run(root, {QStringLiteral("config"), QStringLiteral("branch.main.remote"), QStringLiteral("origin")})
        && run(root, {QStringLiteral("config"), QStringLiteral("branch.main.merge"), QStringLiteral("refs/heads/main")})
        && run(root, {QStringLiteral("update-ref"), QStringLiteral("refs/remotes/origin/main"), QString::fromUtf8(rev)});
}

void checkOriginTip(const QString &root)
{
    CHECK(pointOrigin(root, "HEAD"));
    QStringList args;
    const GitResult named = fillHead(root, &args);
    CHECK(named.leftLabel == QLatin1String("origin/main~1"));
    CHECK(named.rightLabel == QLatin1String("origin/main"));
    CHECK(sameCommit(root, named.leftRev, "HEAD~1"));
    CHECK(pointOrigin(root, "HEAD~1"));
    const GitResult behind = fillHead(root, &args);
    CHECK(behind.leftLabel == QLatin1String("main~1"));
    CHECK(behind.rightLabel == QLatin1String("main"));
}

bool branchSide(const QString &root)
{
    return run(root, {QStringLiteral("checkout"), QStringLiteral("-b"), QStringLiteral("side")})
        && commitText(root, "base\nside\n", "side", "2019-06-02T12:00:00");
}

bool mergeSide(const QString &root)
{
    return run(root, {QStringLiteral("checkout"), QStringLiteral("main")})
        && run(root, {QStringLiteral("merge"), QStringLiteral("--no-ff"), QStringLiteral("-m"), QStringLiteral("land"),
                      QStringLiteral("side")});
}

void checkMergeDiff(const QString &root)
{
    QStringList args;
    const GitResult result = fillHead(root, &args);
    CHECK(sameCommit(root, result.leftRev, "HEAD^1"));
    CHECK(result.leftLabel == QLatin1String("main~1"));
    CHECK(result.rightLabel == QLatin1String("main"));
    CHECK(diffHas(root, args, "side"));
}

void checkDirty(const QString &root)
{
    const QString extra = QDir(root).filePath(QStringLiteral("extra.txt"));
    CHECK(writeAt(extra, QStringLiteral("x\n")));
    expectMode("main", DiffMode::Today, true, root, DiffMode::Uncommitted);
    expectMode("feature", DiffMode::MergeRequest, true, root, DiffMode::MergeRequest);
    CHECK(QFile::remove(extra));
}

void checkStaged(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("a.txt")), QStringLiteral("base\nstaged\n")));
    CHECK(run(root, {QStringLiteral("add"), QStringLiteral("a.txt")}));
    expectMode("main", DiffMode::LastCommit, true, root, DiffMode::Uncommitted);
}

void checkFreshDiff(const QString &root)
{
    QStringList args;
    const GitResult result = fillHead(root, &args);
    CHECK(result.leftLabel == QLatin1String("Empty"));
    CHECK(result.rightLabel == QLatin1String("main"));
    CHECK(diffHas(root, args, "born"));
}

void checkOldRepo(const QString &root)
{
    CHECK(initRepo(root));
    CHECK(commitText(root, "base\n", "start", "2019-06-01T12:00:00"));
    checkKept(root);
    checkHome(root, DiffMode::LastCommit);
    checkOldDiff(root);
    checkOldWip(root);
}

void checkTodayRepo(const QString &root)
{
    CHECK(commitText(root, "base\ntoday-line\n", "today", nullptr));
    expectMode("main", DiffMode::Staged, true, root, DiffMode::Today);
    checkTodayDiff(root);
    checkTodayWip(root);
    checkOriginTip(root);
    checkDirty(root);
    checkStaged(root);
}

void checkMergeRepo(const QString &root)
{
    CHECK(initRepo(root));
    CHECK(commitText(root, "base\n", "start", "2019-06-01T12:00:00"));
    CHECK(branchSide(root));
    CHECK(mergeSide(root));
    expectMode("main", DiffMode::MergeRequest, true, root, DiffMode::Today);
    checkMergeDiff(root);
}

void checkFreshRepo(const QString &root)
{
    CHECK(initRepo(root));
    CHECK(commitText(root, "born\n", "start", nullptr));
    expectMode("main", DiffMode::MergeRequest, true, root, DiffMode::Today);
    checkFreshDiff(root);
}

bool stackChild(const QString &root)
{
    return run(root, {QStringLiteral("checkout"), QStringLiteral("-b"), QStringLiteral("parent")})
        && commitText(root, "base\nparent\n", "parent", "2019-06-02T12:00:00")
        && run(root, {QStringLiteral("checkout"), QStringLiteral("-b"), QStringLiteral("child")});
}

void checkStackedDiff(const QString &root)
{
    GitResult result;
    result.root = root;
    result.branch = QStringLiteral("child");
    QStringList args{QStringLiteral("diff"), QStringLiteral("--no-prefix")};
    fillToday(result, headShort(root), &args);
    CHECK(sameCommit(root, result.leftRev, "HEAD"));
    CHECK(result.leftLabel == QLatin1String("parent"));
    CHECK(result.rightLabel == QLatin1String("child"));
}

void checkOwnTip(const QString &root)
{
    CHECK(commitText(root, "base\nparent\nchild\n", "child", "2019-06-03T12:00:00"));
    GitResult result;
    result.root = root;
    result.branch = QStringLiteral("child");
    QStringList args{QStringLiteral("diff"), QStringLiteral("--no-prefix")};
    fillToday(result, headShort(root), &args);
    CHECK(result.leftLabel == QLatin1String("child"));
    CHECK(result.rightLabel == QLatin1String("child"));
}

void checkStackedRepo(const QString &root)
{
    CHECK(initRepo(root));
    CHECK(commitText(root, "base\n", "start", "2019-06-01T12:00:00"));
    CHECK(stackChild(root));
    checkStackedDiff(root);
    checkOwnTip(root);
}

QString childPath(const QString &path, const char *name)
{
    return QDir(path).filePath(QString::fromUtf8(name));
}

DiffRow dayRow(RowKind kind, int leftNum, int rightNum, const char *left, const char *right)
{
    DiffRow line;
    line.kind = kind;
    line.leftNum = leftNum;
    line.rightNum = rightNum;
    line.leftText = QString::fromUtf8(left);
    line.rightText = QString::fromUtf8(right);
    return line;
}

QString diskText(const QString &root)
{
    QFile file(QDir(root).filePath(QStringLiteral("a.txt")));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

FileDiff textFile(const QList<DiffRow> &rows)
{
    FileDiff file;
    file.oldPath = QStringLiteral("a.txt");
    file.newPath = file.oldPath;
    file.rows = rows;
    return file;
}

QList<DiffRow> dirtyRows()
{
    return {dayRow(RowKind::Context, 1, 1, "keep", "keep"), dayRow(RowKind::Mod, 2, 2, "old", "new"),
            dayRow(RowKind::Add, 0, 3, "", "extra")};
}

QList<DiffRow> stagedRows()
{
    return {dayRow(RowKind::Context, 1, 1, "keep", "keep"), dayRow(RowKind::Mod, 2, 2, "old", "old"),
            dayRow(RowKind::Add, 0, 3, "", "extra")};
}

void prepareRevertRepo(const QString &root)
{
    CHECK(initRepo(root));
    CHECK(commitText(root, "keep\nold\n", "start", nullptr));
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("a.txt")), QStringLiteral("keep\nnew\nextra\n")));
}

void checkWorktreeRevert(const QString &root)
{
    prepareRevertRepo(root);
    RevertPick pick;
    pick.row = 1;
    pick.entire = true;
    QString error;
    CHECK(revertFile(root, QStringLiteral("HEAD"), QString(), textFile(dirtyRows()), {pick}, &error));
    CHECK(error.isEmpty());
    CHECK(diskText(root) == QStringLiteral("keep\nold\nextra\n"));
}

void stageRevert(const QString &root, QString *error)
{
    RevertPick pick;
    pick.row = 2;
    pick.entire = true;
    CHECK(revertFile(root, QStringLiteral("HEAD"), QStringLiteral(":"), textFile(stagedRows()), {pick}, error));
}

void checkIndex(const QString &root)
{
    const QString indexed = runGit(root, {QStringLiteral("show"), QStringLiteral(":a.txt")}).out;
    CHECK(indexed == QStringLiteral("keep\nold\n"));
    CHECK(diskText(root) == indexed);
}

void checkStagedRevert(const QString &root)
{
    CHECK(run(root, {QStringLiteral("add"), QStringLiteral("a.txt")}));
    QString error;
    stageRevert(root, &error);
    CHECK(error.isEmpty());
    checkIndex(root);
}

FileDiff mixedFile()
{
    return textFile({dayRow(RowKind::Context, 1, 1, "keep", "keep"), dayRow(RowKind::Mod, 2, 2, "old", "new")});
}

void writeMixed(const QString &root)
{
    CHECK(initRepo(root));
    CHECK(commitText(root, "keep\nold\n", "start", nullptr));
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("a.txt")), QStringLiteral("keep\r\nnew\n")));
}

void checkMixedEnds(const QString &root)
{
    writeMixed(root);
    RevertPick pick;
    pick.row = 1;
    pick.entire = true;
    QString error;
    CHECK(revertFile(root, QStringLiteral("HEAD"), QString(), mixedFile(), {pick}, &error));
    CHECK(error.isEmpty());
    CHECK(diskText(root) == QStringLiteral("keep\r\nold\n"));
}

void checkLoadReverted(const QString &root)
{
    checkWorktreeRevert(root);
    FileDiff next;
    QString error;
    CHECK(loadReverted(root, QStringLiteral("HEAD"), QString(), textFile(dirtyRows()), &next, &error));
    CHECK(next.adds == 1 && next.dels == 0 && !next.rows.isEmpty());
}

void checkRevertRepos(const QString &path)
{
    checkWorktreeRevert(childPath(path, "revert"));
    checkStagedRevert(childPath(path, "revert"));
    checkMixedEnds(childPath(path, "mixed"));
    checkLoadReverted(childPath(path, "reload"));
}

void checkProject(const QString &root);

void checkSideRepos(const QString &path)
{
    checkMergeRepo(childPath(path, "merged"));
    checkFreshRepo(childPath(path, "fresh"));
    checkStackedRepo(childPath(path, "stacked"));
    checkProject(childPath(path, "project"));
}

void runRepos(const QString &path)
{
    checkOldRepo(childPath(path, "work"));
    checkTodayRepo(childPath(path, "work"));
    checkSideRepos(path);
    checkRevertRepos(path);
    CHECK(discardSource(DiffMode::Today, false, QStringLiteral("abc")).isEmpty()
          && discardSource(DiffMode::Today, true, QStringLiteral("abc")) == QLatin1String("abc"));
}

bool writePng(const QString &root, const QString &name)
{
    QFile shot(QDir(root).filePath(name));
    return shot.open(QIODevice::WriteOnly) && shot.write(QByteArray("\x89PNG\0", 5)) == 5;
}

bool writeShot(const QString &root)
{
    return writePng(root, QStringLiteral("c.png"));
}

bool keepFile(const QString &root)
{
    return writeAt(QDir(root).filePath(QStringLiteral("keep.txt")), QStringLiteral("same\n"))
        && writePng(root, QStringLiteral("keep.png"))
        && run(root, {QStringLiteral("add"), QStringLiteral("keep.txt"), QStringLiteral("keep.png")})
        && run(root, {QStringLiteral("commit"), QStringLiteral("-m"), QStringLiteral("keep")});
}

bool dirtyProject(const QString &root)
{
    return writeAt(QDir(root).filePath(QStringLiteral("a.txt")), QStringLiteral("two\n"))
        && writeAt(QDir(root).filePath(QStringLiteral("b.txt")), QStringLiteral("new\n")) && writeShot(root);
}

bool seedProject(const QString &root)
{
    return initRepo(root) && commitText(root, "one\n", "start", nullptr) && keepFile(root) && dirtyProject(root);
}

GitResult loadProject(const QString &root)
{
    GitResult result;
    result.root = root;
    result.mode = DiffMode::Project;
    result.untracked = {QStringLiteral("b.txt"), QStringLiteral("c.png")};
    QStringList args{QStringLiteral("diff"), QStringLiteral("-w"), QStringLiteral("-W"), QStringLiteral("--no-prefix"),
                     QStringLiteral("--find-renames"), QStringLiteral("--diff-algorithm=histogram")};
    fillProject(result, headShort(root), &args);
    const GitCmd diff = runGit(root, args);
    CHECK(diff.code == 0);
    result.diffText = diff.out;
    addUntracked(&result);
    result.doc = parseDiff(result.diffText);
    addProjectFiles(&result);
    return result;
}

void checkNamed(const GitResult &result, const QString &path, bool plain, bool added, bool binary)
{
    const int index = fileNamed(result.doc, path);
    CHECK(index >= 0);
    if (index < 0)
        return;
    const FileDiff &file = result.doc.files.at(index);
    CHECK(file.plain == plain);
    CHECK(file.added == added);
    CHECK(file.binary == binary);
    CHECK(file.singlePane() == (plain || added));
}

void checkPendingPic(GitResult *result)
{
    const int index = fileNamed(result->doc, QStringLiteral("keep.png"));
    CHECK(index >= 0);
    if (index < 0)
        return;
    CHECK(result->doc.files.at(index).pending && result->doc.files.at(index).plain);
    CHECK(!result->doc.files.at(index).binary);
    CHECK(loadPending(&result->doc.files[index], result->root));
    CHECK(!result->doc.files.at(index).pending && result->doc.files.at(index).binary);
}

void checkProjectFiles(const QString &root)
{
    CHECK(seedProject(root));
    GitResult result = loadProject(root);
    checkNamed(result, QStringLiteral("a.txt"), false, false, false);
    checkNamed(result, QStringLiteral("keep.txt"), true, false, false);
    CHECK(result.doc.files.at(fileNamed(result.doc, QStringLiteral("keep.txt"))).pending);
    checkNamed(result, QStringLiteral("b.txt"), false, true, false);
    checkNamed(result, QStringLiteral("c.png"), false, true, true);
    checkPendingPic(&result);
}

bool matchedHead(const QString &root)
{
    FileDiff prior;
    prior.oldPath = QStringLiteral("a.txt");
    prior.newPath = prior.oldPath;
    FileDiff next;
    QString error;
    return loadReverted(root, QStringLiteral("HEAD"), QString(), prior, &next, &error) && next.path().isEmpty();
}

bool listedPlain(const QString &root)
{
    FileDiff plain;
    return loadWorkFile(root, QStringLiteral("a.txt"), &plain) && plain.plain && plain.singlePane();
}

void checkProjectRestore(const QString &root)
{
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("a.txt")), QStringLiteral("one\n")));
    CHECK(matchedHead(root) && listedPlain(root));
}

QString keepText(GitResult *result)
{
    const int index = fileNamed(result->doc, QStringLiteral("keep.txt"));
    if (index < 0)
        return {};
    loadPending(&result->doc.files[index], result->root);
    return result->doc.files.at(index).rows.value(0).rightText;
}

void markKeep(GitResult *result)
{
    const int same = fileNamed(result->doc, QStringLiteral("keep.txt"));
    if (same < 0)
        return;
    loadPending(&result->doc.files[same], result->root);
    if (result->doc.files.at(same).rows.isEmpty())
        return;
    result->doc.files[same].rows[0].rightText = QStringLiteral("cached");
    result->doc.files[same].rows[0].leftText = QStringLiteral("cached");
}

GitResult reuseProject(const QString &root, const QList<FileDiff> &prior)
{
    GitResult result;
    result.root = root;
    addProjectFiles(&result, prior);
    return result;
}

void checkProjectReuse(const QString &root)
{
    GitResult first = loadProject(root);
    markKeep(&first);
    GitResult cached = reuseProject(root, first.doc.files);
    CHECK(keepText(&cached) == QLatin1String("cached"));
    CHECK(writeAt(QDir(root).filePath(QStringLiteral("keep.txt")), QStringLiteral("changed\n")));
    GitResult changed = reuseProject(root, first.doc.files);
    CHECK(keepText(&changed) == QLatin1String("changed"));
}

void checkPackedFile(const QString &root, const QString &path, bool packed, int rows)
{
    FileDiff file;
    CHECK(loadWorkFile(root, path, &file));
    CHECK(file.packed == packed);
    CHECK(file.binary == packed);
    CHECK(file.rows.size() == rows);
}

bool writePackedJs(const QString &root)
{
    const QDir dir(root);
    const QString packed = QString(200, QLatin1Char('x')) + QLatin1Char('\n');
    return writeAt(dir.filePath(QStringLiteral("packed.js")), packed)
        && writeAt(dir.filePath(QStringLiteral("plain.js")), QStringLiteral("var n = 1;\n"));
}

bool writePackedCss(const QString &root)
{
    const QDir dir(root);
    const QString packed = QString(200, QLatin1Char('x')) + QLatin1Char('\n');
    return writeAt(dir.filePath(QStringLiteral("packed.css")), packed)
        && writeAt(dir.filePath(QStringLiteral("plain.css")), QStringLiteral("a { color: red; }\n"));
}

bool writeBannerJs(const QString &root)
{
    return writeAt(QDir(root).filePath(QStringLiteral("banner.js")),
                   QStringLiteral("/*! lib */\n") + QString(1000, QLatin1Char('x')) + QLatin1Char('\n'));
}

void checkPackedLoad(const QString &root)
{
    CHECK(writePackedJs(root));
    CHECK(writePackedCss(root));
    CHECK(writeBannerJs(root));
    checkPackedFile(root, QStringLiteral("packed.js"), true, 0);
    checkPackedFile(root, QStringLiteral("plain.js"), false, 1);
    checkPackedFile(root, QStringLiteral("banner.js"), true, 1);
    checkPackedFile(root, QStringLiteral("packed.css"), true, 0);
    checkPackedFile(root, QStringLiteral("plain.css"), false, 1);
}

void checkPackedFresh(const QString &root)
{
    GitResult fresh;
    fresh.root = root;
    fresh.worktree = true;
    fresh.untracked = {QStringLiteral("packed.js")};
    addUntracked(&fresh);
    fresh.doc = parseDiff(fresh.diffText);
    CHECK(fresh.doc.files.size() == 1 && fresh.doc.files.at(0).packed && fresh.doc.files.at(0).added);
}

void checkProject(const QString &root)
{
    checkProjectFiles(root);
    CHECK(projectFiles(root).contains(QStringLiteral("keep.txt")));
    CHECK(discardSource(DiffMode::Project, true, QStringLiteral("HEAD")) == QLatin1String("HEAD"));
    checkProjectRestore(root);
    checkProjectReuse(root);
    checkPackedLoad(root);
    checkPackedFresh(root);
    expectMode("feature", DiffMode::Project, false, root, DiffMode::Project);
}

// A readable file under a seeded root.
bool putFile(const QString &root, const char *rel, const char *text)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(text) >= 0;
}

// Raw bytes, for a file that must not read as text.
bool putBytes(const QString &root, const char *rel, const char *bytes, int size)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(bytes, size) >= 0;
}

void checkVaultDocMeta(const QString &root, const GitResult &result)
{
    CHECK(result.mode == DiffMode::Project);
    CHECK(result.root == QDir::cleanPath(root));
    CHECK(result.title == QDir(root).dirName());
    CHECK(result.error.isEmpty());
}

void checkVaultDocPaths(const GitResult &result)
{
    CHECK(fileNamed(result.doc, QStringLiteral("Island.md")) >= 0);
    CHECK(fileNamed(result.doc, QStringLiteral("notes/Today.md")) >= 0);
    CHECK(fileNamed(result.doc, QStringLiteral(".obsidian/config.json")) < 0);
    const FileDiff &first = result.doc.files.at(0);
    CHECK(first.path() < result.doc.files.at(1).path());
    CHECK(first.plain && first.pending);
}

void checkVaultPending(const QString &root, GitResult *result)
{
    const int index = fileNamed(result->doc, QStringLiteral("notes/Today.md"));
    CHECK(index >= 0);
    if (index < 0)
        return;
    CHECK(loadPending(&result->doc.files[index], root));
    CHECK(!result->doc.files.at(index).pending && !result->doc.files.at(index).binary);
}

void checkVaultRows(const FileDiff &file)
{
    CHECK(file.rows.size() == 1);
    CHECK(file.rows.at(0).kind == RowKind::Context);
    CHECK(file.rows.at(0).leftNum == 1);
    CHECK(file.rows.at(0).rightText == QLatin1String("Diary"));
}

void checkVaultPicture(const QString &root, GitResult *result)
{
    const int index = fileNamed(result->doc, QStringLiteral("shots/shot.png"));
    CHECK(index >= 0);
    if (index < 0)
        return;
    CHECK(loadPending(&result->doc.files[index], root));
    const FileDiff &file = result->doc.files.at(index);
    CHECK(!file.pending && file.binary);
}

void checkVaultNote(const QString &root, GitResult *result)
{
    const int index = fileNamed(result->doc, QStringLiteral("notes/Today.md"));
    CHECK(index >= 0);
    if (index < 0)
        return;
    checkVaultPending(root, result);
    checkVaultRows(result->doc.files.at(index));
}

void seedVault(const QString &root)
{
    putFile(root, "notes/Today.md", "Diary\n");
    putFile(root, "Island.md", "Isle\n");
    putFile(root, ".obsidian/config.json", "{}\n");
    putBytes(root, "shots/shot.png", "\0png\0", 5);
}

void checkVault(const QString &parent)
{
    QTemporaryDir vault(QDir(parent).filePath(QStringLiteral("vault-XXXXXX")));
    CHECK(vault.isValid());
    if (!vault.isValid())
        return;
    const QString root = vault.path();
    seedVault(root);
    GitResult result;
    fillDir(&result, root, {});
    checkVaultDocMeta(root, result);
    checkVaultDocPaths(result);
    checkVaultNote(root, &result);
    checkVaultPicture(root, &result);
}

} // namespace

int main()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    if (dir.isValid())
        runRepos(dir.path());
    checkVault(dir.path());
    if (g_fails)
        qCritical() << g_fails << "failures";
    return g_fails == 0 ? 0 : 1;
}
