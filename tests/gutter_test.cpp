// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"
#include "DiffColors.hpp"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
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

bool writeLines(const QString &path, int lines)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    for (int line = 1; line <= lines; ++line) {
        const QByteArray text = QByteArray::number(line) + '\n';
        if (file.write(text) != text.size())
            return false;
    }
    return true;
}

FileDiff unreadFile(const QString &path)
{
    FileDiff file;
    file.oldPath = path;
    file.newPath = path;
    file.plain = true;
    file.pending = true;
    file.guessRows = 40;
    return file;
}

void showDoc(DiffCanvas *canvas, const QString &root, const FileDiff &file)
{
    DiffDoc doc;
    doc.files.append(file);
    canvas->setRoot(root);
    canvas->resize(800, 600);
    canvas->show();
    canvas->setDoc(doc, {});
    QApplication::processEvents();
}

int paintedGutter(DiffCanvas *canvas)
{
    const QImage shot = canvas->viewport()->grab().toImage();
    const qreal dpr = shot.devicePixelRatio();
    const int y = int((canvas->headerHeight() + 8) * dpr);
    int width = 0;
    while (width < shot.width() && shot.pixelColor(width, y) == kGutter)
        ++width;
    return int(width / dpr);
}

int unreadWidth(const QString &path, int lines)
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    CHECK(writeLines(QDir(dir.path()).filePath(path), lines));
    DiffCanvas canvas;
    showDoc(&canvas, dir.path(), unreadFile(path));
    return paintedGutter(&canvas);
}

void checkUnreadGutters()
{
    const int shortW = unreadWidth(QStringLiteral("short.txt"), 40);
    const int midW = unreadWidth(QStringLiteral("mid.txt"), 120);
    const int longW = unreadWidth(QStringLiteral("long.txt"), 1200);
    CHECK(shortW > 0);
    CHECK(midW > shortW);
    CHECK(longW > midW);
}

FileDiff stubFile(int index)
{
    FileDiff file;
    const QString path = QStringLiteral("stub/%1.txt").arg(index);
    file.oldPath = path;
    file.newPath = path;
    file.plain = true;
    file.pending = true;
    file.guessRows = 20;
    return file;
}

DiffDoc largeDoc(const QString &path)
{
    DiffDoc doc;
    for (int index = 0; index < 4000; ++index)
        doc.files.append(stubFile(index));
    doc.files.append(unreadFile(path));
    return doc;
}

qint64 showLongFile(const QString &root, const DiffDoc &doc, int file)
{
    DiffCanvas canvas;
    canvas.setRoot(root);
    canvas.resize(800, 600);
    canvas.show();
    canvas.setDoc(doc, {});
    QApplication::processEvents();
    QElapsedTimer clock;
    clock.start();
    canvas.showFile(file);
    QApplication::processEvents();
    canvas.viewport()->grab();
    return clock.elapsed();
}

void checkLongFileShow()
{
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = QStringLiteral("long.txt");
    CHECK(writeLines(QDir(dir.path()).filePath(path), 2000));
    const DiffDoc doc = largeDoc(path);
    CHECK(showLongFile(dir.path(), doc, doc.files.size() - 1) < 800);
}

} // namespace

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    useDiffColors(false);
    checkUnreadGutters();
    checkLongFileShow();
    Q_UNUSED(app);
    return g_fails == 0 ? 0 : 1;
}
