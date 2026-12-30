// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"
#include "DiffDoc.hpp"
#include "GitBlame.hpp"

#include <QApplication>
#include <QDebug>
#include <QMouseEvent>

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

DiffRow sampleRow(int line)
{
    DiffRow row;
    row.kind = RowKind::Mod;
    row.leftNum = line;
    row.rightNum = line;
    row.leftText = QStringLiteral("int value = 1;");
    row.rightText = QStringLiteral("int value = 2;");
    return row;
}

FileDiff sampleFile()
{
    FileDiff file;
    file.oldPath = QStringLiteral("src/app.cpp");
    file.newPath = file.oldPath;
    file.adds = 1;
    file.dels = 1;
    file.rows = {sampleRow(1), sampleRow(2), sampleRow(3)};
    return file;
}

BlameLine sampleLine()
{
    BlameLine line;
    line.hash = QStringLiteral("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    line.author = QStringLiteral("Jane Doe");
    line.mail = QStringLiteral("jane@example.com");
    line.summary = QStringLiteral("change value");
    line.time = 1634745600;
    return line;
}

BlameSides sampleBlame()
{
    BlameSides sides;
    sides.left.lines = {{}, sampleLine(), sampleLine(), sampleLine()};
    sides.right.lines = sides.left.lines;
    fillBlameLabels(sides);
    return sides;
}

void sendMouse(DiffCanvas *canvas, QEvent::Type type, const QPoint &pos, Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, QPointF(pos), QPointF(canvas->viewport()->mapToGlobal(pos)), button, buttons, Qt::NoModifier);
    QApplication::sendEvent(canvas->viewport(), &event);
}

int blameEdge(DiffCanvas *canvas, int y, int from, int to)
{
    for (int x = from; x < to; ++x) {
        sendMouse(canvas, QEvent::MouseMove, {x, y}, Qt::NoButton, Qt::NoButton);
        if (canvas->viewport()->cursor().shape() == Qt::SplitHCursor)
            return x;
    }
    return -1;
}

int leftBlameEdge(DiffCanvas *canvas, int y)
{
    return blameEdge(canvas, y, 24, canvas->viewport()->width() / 2 - 24);
}

int rightBlameEdge(DiffCanvas *canvas, int y)
{
    return blameEdge(canvas, y, canvas->viewport()->width() / 2 + 24, canvas->viewport()->width() - 24);
}

void dragEdge(DiffCanvas *canvas, int from, int to, int y)
{
    sendMouse(canvas, QEvent::MouseButtonPress, {from, y}, Qt::LeftButton, Qt::LeftButton);
    sendMouse(canvas, QEvent::MouseMove, {to, y}, Qt::NoButton, Qt::LeftButton);
    sendMouse(canvas, QEvent::MouseButtonRelease, {to, y}, Qt::LeftButton, Qt::NoButton);
    QApplication::processEvents();
}

void openBlame(DiffCanvas *canvas)
{
    canvas->resize(900, 640);
    canvas->show();
    QApplication::processEvents();
    DiffDoc doc;
    doc.files = {sampleFile()};
    canvas->setDoc(doc, {});
    canvas->setBlame(QStringLiteral("src/app.cpp"), sampleBlame());
    QApplication::processEvents();
}

int checkWiden(DiffCanvas *canvas, int y, int edge)
{
    const int right = rightBlameEdge(canvas, y);
    dragEdge(canvas, edge, edge + 72, y);
    CHECK(canvas->blameWidthSet() > 0);
    const int wider = leftBlameEdge(canvas, y);
    CHECK(wider >= edge + 60);
    CHECK(rightBlameEdge(canvas, y) >= right + 60);
    return wider;
}

void checkShrink(DiffCanvas *canvas, int y, int wider)
{
    dragEdge(canvas, wider, wider - 36, y);
    CHECK(leftBlameEdge(canvas, y) <= wider - 24);
}

void checkReset(DiffCanvas *canvas, int y, int edge, int wider)
{
    sendMouse(canvas, QEvent::MouseButtonDblClick, {wider, y}, Qt::LeftButton, Qt::LeftButton);
    QApplication::processEvents();
    CHECK(canvas->blameWidthSet() == 0);
    CHECK(qAbs(leftBlameEdge(canvas, y) - edge) <= 6);
}

void checkSaved(DiffCanvas *canvas, int y, int edge)
{
    canvas->setBlameWidth(400);
    QApplication::processEvents();
    CHECK(canvas->blameWidthSet() == 400);
    CHECK(leftBlameEdge(canvas, y) >= edge + 36);
    canvas->setBlameWidth(0);
    QApplication::processEvents();
    CHECK(qAbs(leftBlameEdge(canvas, y) - edge) <= 6);
}

void checkResize()
{
    DiffCanvas canvas;
    openBlame(&canvas);
    const int y = canvas.headerHeight() + 8;
    const int edge = leftBlameEdge(&canvas, y);
    CHECK(edge > 0);
    CHECK(rightBlameEdge(&canvas, y) > canvas.viewport()->width() / 2);
    const int wider = checkWiden(&canvas, y, edge);
    checkShrink(&canvas, y, wider);
    checkReset(&canvas, y, edge, leftBlameEdge(&canvas, y));
    checkSaved(&canvas, y, edge);
}

} // namespace

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    checkResize();
    if (g_fails)
        qCritical() << g_fails << "failures";
    Q_UNUSED(app);
    return g_fails;
}
