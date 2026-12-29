// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlamePopup.hpp"

#include "DiffColors.hpp"
#include "GitBlame.hpp"
#include "GitDetail.hpp"

#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QMenu>
#include <QScrollBar>
#include <QSet>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTimer>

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

QString sampleBlame()
{
    return QStringLiteral(
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 1 1 2\n"
        "author JaneDoe\n"
        "author-mail <jane@example.com>\n"
        "author-time 1634745600\n"
        "author-tz +0000\n"
        "committer JaneDoe\n"
        "committer-mail <jane@example.com>\n"
        "committer-time 1634745600\n"
        "committer-tz +0000\n"
        "summary first\n"
        "filename src/a.cpp\n"
        "\tint a() {\n"
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 2 2\n"
        "\t  return 1;\n"
        "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb 3 3 1\n"
        "author JohnDoe\n"
        "author-mail <john@example.com>\n"
        "author-time 1615161600\n"
        "author-tz +0000\n"
        "committer JohnDoe\n"
        "committer-mail <john@example.com>\n"
        "committer-time 1615161600\n"
        "committer-tz +0000\n"
        "summary second\n"
        "filename src/a.cpp\n"
        "\t}\n");
}

void checkAuthors(const BlameFile &file)
{
    CHECK(file.lines.size() == 4);
    CHECK(file.lines.at(1).author == QLatin1String("JaneDoe"));
    CHECK(file.lines.at(2).author == QLatin1String("JaneDoe"));
    CHECK(file.lines.at(3).author == QLatin1String("JohnDoe"));
}

void checkMail(const BlameFile &file)
{
    CHECK(file.lines.at(1).mail == QLatin1String("jane@example.com"));
    CHECK(file.lines.at(2).mail == QLatin1String("jane@example.com"));
    CHECK(file.lines.at(3).mail == QLatin1String("john@example.com"));
}

void checkNewest(const BlameFile &file)
{
    CHECK(file.newest == QLatin1String("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
    CHECK(file.lines.at(1).newest);
    CHECK(!file.lines.at(3).newest);
}

BlameSides interleaved()
{
    BlameSides sides;
    auto &left = sides.left.lines;
    auto &right = sides.right.lines;
    left.resize(kBlameTones + 1);
    for (int i = 1; i <= kBlameTones; ++i)
        left[i].hash = QString::number(i);
    // The last commit would reuse the first color, but they touch on the right.
    right = {{}, left[3], left[1], left.last(), left[3], {}};
    right.last().hash = QString(40, QLatin1Char('0'));
    return sides;
}

void checkCrowded()
{
    BlameSides sides = interleaved();
    const auto &left = sides.left.lines;
    auto &right = sides.right.lines;
    // One commit touches every regular color, so none is safe to reuse.
    for (int i = 1; i < kBlameTones; ++i)
        right << left.last() << left[i];
    fillBlameLabels(sides);
    for (int i = 1; i < kBlameTones; ++i)
        CHECK(left.last().tone != left[i].tone);
    CHECK(left.last().tone != right[5].tone);
}

void checkPalette(const BlameSides &sides)
{
    QSet<int> colors;
    for (int i = 1; i < kBlameTones; ++i)
        colors.insert(sides.left.lines.at(i).tone);
    CHECK(colors.size() == kBlameTones - 1);
    CHECK(!colors.contains(sides.right.lines.last().tone));
}

void checkTones(const BlameFile &file)
{
    CHECK(file.lines.at(1).tone == file.lines.at(2).tone);
    CHECK(file.lines.at(1).tone != file.lines.at(3).tone);
    BlameSides sides = interleaved();
    fillBlameLabels(sides);
    checkPalette(sides);
    const auto &left = sides.left.lines;
    const auto &right = sides.right.lines;
    CHECK(right[1].tone == left[3].tone);
    CHECK(right[1].tone == right[4].tone);
    CHECK(right[2].tone == left[1].tone);
    CHECK(right[3].tone != right[2].tone);
    CHECK(right[3].tone != right[4].tone);
}

BlameLine datedLine(int offset)
{
    BlameLine line;
    line.hash = QStringLiteral("cccccccccccccccccccccccccccccccccccccccc");
    line.author = QStringLiteral("JaneDoe");
    line.time = QDateTime(QDate::currentDate().addDays(offset), QTime(12, 0)).toSecsSinceEpoch();
    return line;
}

void checkColumns()
{
    BlameSides sides;
    sides.left.lines = {{}, datedLine(0), datedLine(-1), datedLine(-2)};
    fillBlameLabels(sides);
    const auto &lines = sides.left.lines;
    CHECK(lines[1].date == QLatin1String("Today"));
    CHECK(lines[2].date == QLatin1String("Yesterday"));
    CHECK(lines[3].date == QDate::currentDate().addDays(-2).toString(QStringLiteral("dd.MM.yy")));
    for (int i = 1; i <= 3; ++i)
        CHECK(lines[i].author == QLatin1String("JaneDoe"));
}

void checkHeader(const BlamePopup &popup)
{
    QRect author, time;
    for (auto *label : popup.findChildren<QLabel *>()) {
        if (label->text() == QLatin1String("JaneDoe *"))
            author = label->geometry();
        if (label->text().endsWith(QLatin1String(" 12:00")))
            time = label->geometry();
    }
    CHECK(author.isValid() && author.right() < time.left());
}

void checkType(const QTextDocument *doc)
{
    const auto title = doc->find(QStringLiteral("Heading")).charFormat().font();
    CHECK(title.pixelSize() == doc->defaultFont().pixelSize() && title.weight() == QFont::DemiBold);
    CHECK(doc->find(QStringLiteral("bold")).charFormat().font().bold());
}

void checkBody(const QTextDocument *doc)
{
    CHECK(doc->lastBlock().textList());
    CHECK(doc->toPlainText().contains(QStringLiteral("link (https://example.com)")));
    CHECK(doc->find(QStringLiteral("link")).charFormat().foreground().color() == kFile);
}

void checkWrap(QTextBrowser *text, bool scrolls)
{
    QApplication::processEvents();
    auto *bar = text->verticalScrollBar();
    CHECK((bar->maximum() > 0) == scrolls);
    CHECK(bar->value() == 0);
    const int room = text->width() - (scrolls ? bar->sizeHint().width() : 0);
    CHECK(text->document()->textWidth() == room);
}

void checkScroll(BlamePopup &popup, BlameLine line, QTextBrowser *text)
{
    line.summary = QStringLiteral("Paragraph\n\n").repeated(100);
    popup.present(line, {20, 20});
    checkWrap(text, true);
    // The second long message keeps the same popup size, so no resize event corrects the wrap width.
    line.summary = QStringLiteral("A long line of text ").repeated(400);
    popup.present(line, {20, 20});
    checkWrap(text, true);
    const int high = popup.height();
    useDiffColors(false);
    line.summary = QStringLiteral("Short");
    popup.present(line, {20, 20});
    checkWrap(text, false);
    CHECK(popup.height() < high);
}

void checkPopup()
{
    useDiffColors(true);
    BlamePopup popup(nullptr);
    BlameLine line = datedLine(0);
    auto *text = popup.findChild<QTextBrowser *>();
    checkScroll(popup, line, text);
    line.newest = true;
    line.mail = QStringLiteral("jane@example.com");
    line.summary = QStringLiteral("Subject\n\n# Heading\n\nBody **bold** and [link](https://example.com)\n\n- Item");
    popup.present(line, {20, 20});
    checkHeader(popup);
    checkType(text->document());
    checkBody(text->document());
}

void checkBlameClip()
{
    BlameLine line = datedLine(0);
    line.summary = QStringLiteral("add clip\n\nwhy this file");
    CHECK(blameClip(line, false) == line.hash);
    CHECK(blameClip(line, true) == line.hash + QStringLiteral("\n\nadd clip\n\nwhy this file"));
    line.hash = QString(40, QLatin1Char('0'));
    CHECK(blameClip(line, true).isEmpty());
}

QStringList openCopyMenu(QWidget *target)
{
    QStringList titles;
    QTimer::singleShot(0, [&titles] {
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            auto *menu = qobject_cast<QMenu *>(widget);
            if (!menu || !menu->isVisible())
                continue;
            for (QAction *action : menu->actions())
                titles << action->text();
            menu->close();
        }
    });
    const QPoint pos(8, 8);
    QContextMenuEvent event(QContextMenuEvent::Mouse, pos, target->mapToGlobal(pos));
    QApplication::sendEvent(target, &event);
    QApplication::processEvents();
    return titles;
}

void checkCopyTitles(QWidget *target)
{
    const QStringList titles = openCopyMenu(target);
    CHECK(titles.contains(QStringLiteral("Copy Revision")));
    CHECK(titles.contains(QStringLiteral("Copy Revision and Description")));
}

void checkCopyMenu()
{
    BlamePopup popup(nullptr);
    BlameLine line = datedLine(0);
    line.summary = QStringLiteral("add clip");
    popup.present(line, {20, 20});
    QApplication::processEvents();
    checkCopyTitles(&popup);
    checkCopyTitles(popup.findChild<QTextBrowser *>()->viewport());
}

void checkEmptyPopup()
{
    BlamePopup popup(nullptr);
    BlameLine line = datedLine(0);
    line.hash = QString(40, QLatin1Char('0'));
    popup.present(line, {20, 20});
    CHECK(popup.findChild<QTextBrowser *>()->isHidden());
    CHECK(popup.height() >= popup.fontMetrics().height());
}

void checkHeaderFit()
{
    BlamePopup popup(nullptr);
    BlameLine line = datedLine(0);
    line.summary = QStringLiteral("Subject");
    popup.present(line, {20, 20});
    QApplication::processEvents();
    const int compact = popup.height();
    line.author = QString(80, QLatin1Char('W'));
    popup.present(line, {20, 20});
    QApplication::processEvents();
    CHECK(popup.height() > compact);
    line.author = QStringLiteral("Short");
    popup.present(line, {20, 20});
    CHECK(popup.height() == compact);
}

void checkUncommittedLine()
{
    BlameSides sides;
    sides.right = parseBlame(QStringLiteral(
        "0000000000000000000000000000000000000000 1 1 1\n"
        "author Not Committed Yet\n"
        "author-mail <not.committed.yet>\n"
        "author-time 1634745600\n"
        "summary local\n"
        "\tlocal\n"
        "0000000aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 2 2 1\n"
        "author-time 1634745500\n"
        "\tcommitted\n"));
    fillBlameLabels(sides);
    const auto &lines = sides.right.lines;
    CHECK(lines[1].author == QLatin1String("Not Committed Yet"));
    CHECK(lines[1].mail.isEmpty());
    CHECK(lines[2].newest);
    CHECK(lines[1].tone != lines[2].tone);
}

void checkExternalFile()
{
    const BlameFile file = parseBlame(QStringLiteral(
        "0000000000000000000000000000000000000000 1 1 1\n"
        "author External file (--contents)\n"
        "author-mail <external.file>\n"
        "author-time 1634745600\n"
        "summary stdin\n"
        "\tlocal\n"));
    CHECK(file.lines.at(1).author == QLatin1String("Not Committed Yet"));
    CHECK(file.lines.at(1).mail.isEmpty());
}

void checkSummary(const BlameFile &file)
{
    CHECK(file.lines.at(1).summary == QLatin1String("first"));
    CHECK(file.lines.at(2).summary == QLatin1String("first"));
    CHECK(file.lines.at(3).summary == QLatin1String("second"));
}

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

bool commitFile(const QString &root, const QString &text, const QString &message)
{
    const QString path = QDir(root).filePath(QStringLiteral("a.cpp"));
    return writeAt(path, text) && run(root, {QStringLiteral("add"), QStringLiteral("a.cpp")})
        && run(root, {QStringLiteral("commit"), QStringLiteral("-m"), message});
}

bool commitPair(const QString &root, const QString &left, const QString &right, const QString &message)
{
    return writeAt(QDir(root).filePath(QStringLiteral("a.cpp")), left)
        && writeAt(QDir(root).filePath(QStringLiteral("b.cpp")), right)
        && run(root, {QStringLiteral("add"), QStringLiteral("a.cpp"), QStringLiteral("b.cpp")})
        && run(root, {QStringLiteral("commit"), QStringLiteral("-m"), message});
}

bool initRepo(const QString &root)
{
    return run(root, {QStringLiteral("init"), QStringLiteral("-b"), QStringLiteral("main")})
        && run(root, {QStringLiteral("config"), QStringLiteral("user.email"), QStringLiteral("test@example.com")})
        && run(root, {QStringLiteral("config"), QStringLiteral("user.name"), QStringLiteral("Test")});
}

bool blamedLine(const QString &root, int line, const char *summary)
{
    const BlameFile file = loadBlame(root, QString(), QStringLiteral("a.cpp"));
    return file.lines.size() > line && file.lines.at(line).summary == QLatin1String(summary);
}

bool blamedAs(const QString &root, const char *summary)
{
    return blamedLine(root, 1, summary);
}

bool makeSpaceRepo(const QString &root)
{
    return initRepo(root) && commitFile(root, QStringLiteral("int x = 1;\n"), QStringLiteral("add x"))
        && commitFile(root, QStringLiteral("int  x = 1;\n"), QStringLiteral("whitespace"));
}

bool dirtySpace(const QString &root)
{
    return writeAt(QDir(root).filePath(QStringLiteral("a.cpp")), QStringLiteral("int   x = 1;\n"))
        && blamedAs(root, "add x");
}

bool realChange(const QString &root)
{
    return commitFile(root, QStringLiteral("int x = 2;\n"), QStringLiteral("change value"))
        && blamedAs(root, "change value");
}

void checkSpaceBlame()
{
    QTemporaryDir dir;
    CHECK(dir.isValid() && makeSpaceRepo(dir.path()) && blamedAs(dir.path(), "add x") && dirtySpace(dir.path())
          && realChange(dir.path()));
}

bool makeSwapRepo(const QString &root)
{
    return initRepo(root)
        && commitFile(root,
                      QStringLiteral("int alphaValue = 1000;\nint alphaOther = 2000;\nint betaValue = 3000;\n"
                                     "int betaOther = 4000;\n"),
                      QStringLiteral("add blocks"))
        && commitFile(root,
                      QStringLiteral("int betaValue = 3000;\nint betaOther = 4000;\nint alphaValue = 1000;\n"
                                     "int alphaOther = 2000;\n"),
                      QStringLiteral("swap blocks"));
}

bool makeCrossRepo(const QString &root)
{
    return initRepo(root)
        && commitPair(root, QStringLiteral("int keep = 1;\n"),
                      QStringLiteral("int copiedFromOtherFileValue = 12345;\nint copiedFromOtherFileOther = 67890;\n"),
                      QStringLiteral("add source"))
        && commitPair(root,
                      QStringLiteral("int keep = 1;\nint copiedFromOtherFileValue = 12345;\n"
                                     "int copiedFromOtherFileOther = 67890;\n"),
                      QStringLiteral("int gone = 0;\n"), QStringLiteral("move across"));
}

void checkMoveBlame()
{
    QTemporaryDir swap;
    QTemporaryDir cross;
    CHECK(swap.isValid() && makeSwapRepo(swap.path()) && blamedLine(swap.path(), 3, "add blocks"));
    CHECK(cross.isValid() && makeCrossRepo(cross.path()) && blamedLine(cross.path(), 2, "add source"));
}

bool makeLongRepo(const QString &root)
{
    return initRepo(root)
        && writeAt(QDir(root).filePath(QStringLiteral("a.cpp")), QStringLiteral("int x = 1;\n"))
        && run(root, {QStringLiteral("add"), QStringLiteral("a.cpp")})
        && run(root, {QStringLiteral("commit"), QStringLiteral("-m"),
                      QStringLiteral("subject line\n\nlong body first\nlong body second")});
}

void checkLongBlame()
{
    QTemporaryDir dir;
    CHECK(dir.isValid() && makeLongRepo(dir.path())
          && blamedAs(dir.path(), "subject line\n\nlong body first\nlong body second"));
}

bool writeBytes(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(bytes) == bytes.size();
}

bool commitBytes(const QString &root, const QByteArray &bytes, const QString &message)
{
    const QString path = QDir(root).filePath(QStringLiteral("clip.bin"));
    return writeBytes(path, bytes) && run(root, {QStringLiteral("add"), QStringLiteral("clip.bin")})
        && run(root, {QStringLiteral("commit"), QStringLiteral("-m"), message});
}

bool makeClipRepo(const QString &root)
{
    return initRepo(root) && commitBytes(root, QByteArray("GIF\0clip", 8), QStringLiteral("add clip\n\nwhy this file"));
}

void checkFileBlame()
{
    QTemporaryDir dir;
    CHECK(dir.isValid() && makeClipRepo(dir.path()));
    const BlameFile committed = loadFileBlame(dir.path(), QString(), QStringLiteral("clip.bin"));
    CHECK(committed.lines.value(1).summary == QLatin1String("add clip\n\nwhy this file"));
}

void checkDirtyFileBlame()
{
    QTemporaryDir dir;
    CHECK(dir.isValid() && makeClipRepo(dir.path())
          && writeBytes(QDir(dir.path()).filePath(QStringLiteral("clip.bin")), QByteArray("GIF\0next", 8))
          && loadFileBlame(dir.path(), QString(), QStringLiteral("clip.bin")).lines.value(1).author
              == QLatin1String("Not Committed Yet"));
}

void parseSample()
{
    BlameSides sides{parseBlame(sampleBlame()), {}};
    fillBlameLabels(sides);
    const BlameFile &file = sides.left;
    checkAuthors(file);
    checkMail(file);
    checkNewest(file);
    checkTones(file);
    checkSummary(file);
    checkUncommittedLine();
    checkExternalFile();
    checkColumns();
    checkSpaceBlame();
    checkMoveBlame();
    checkLongBlame();
    checkFileBlame();
    checkDirtyFileBlame();
}

} // namespace

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QFont font = app.font();
    font.setPixelSize(12);
    app.setFont(font);
    parseSample();
    checkCrowded();
    checkPopup();
    checkBlameClip();
    checkCopyMenu();
    checkEmptyPopup();
    checkHeaderFit();
    if (g_fails)
        qCritical() << g_fails << "failures";
    Q_UNUSED(app);
    return g_fails;
}
