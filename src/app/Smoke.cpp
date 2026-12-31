// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "Smoke.hpp"

#include "DiffCanvas.hpp"
#include "MainWindow.hpp"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDebug>
#include <QDir>
#include <QListWidget>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QThread>
#include <QTimer>

namespace {

void clickGutter(DiffCanvas *canvas)
{
    canvas->setScrollTop(0);
    const int last = canvas->viewport()->height();
    for (int y = canvas->headerHeight() + 2; y < last; y += 4) {
        const QPoint pos(8, y);
        QMouseEvent press(QEvent::MouseButtonPress, QPointF(pos), QPointF(canvas->viewport()->mapToGlobal(pos)),
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(canvas->viewport(), &press);
        if (canvas->hasSelection())
            return;
    }
}

void triggerCopy(MainWindow &window)
{
    for (QAction *action : window.actions()) {
        if (action->text() == QLatin1String("Copy Reviews"))
            action->trigger();
    }
}

void logClip(const QString &clip, const QListWidget *list)
{
    qCritical().noquote() << QStringLiteral("clipboard:") << clip
                          << QStringLiteral("notes:") << (list ? list->count() : -1)
                          << QStringLiteral("row:") << (list ? list->currentRow() : -1);
}

void logEditor(QPlainTextEdit *editor, DiffCanvas *canvas)
{
    qCritical().noquote() << QStringLiteral("editor:") << (editor ? editor->toPlainText() : QStringLiteral("missing"))
                          << QStringLiteral("view:") << canvas->viewport()->size();
}

void logSmoke(MainWindow &window, QPlainTextEdit *editor, DiffCanvas *canvas, const QString &clip)
{
    logClip(clip, window.findChild<QListWidget *>());
    logEditor(editor, canvas);
}

bool commentsMatch(MainWindow &window, QPlainTextEdit *editor, DiffCanvas *canvas)
{
    const QString clip = QGuiApplication::clipboard()->text();
    if (clip.contains(QStringLiteral("## `")) && clip.contains(QStringLiteral("Check this.")))
        return true;
    logSmoke(window, editor, canvas, clip);
    return false;
}

bool checkComments(MainWindow &window)
{
    auto *canvas = window.findChild<DiffCanvas *>();
    if (!canvas)
        return false;
    clickGutter(canvas);
    auto *editor = window.findChild<QPlainTextEdit *>();
    if (editor)
        editor->setPlainText(QStringLiteral("Check this."));
    triggerCopy(window);
    return commentsMatch(window, editor, canvas);
}

void saveShot(MainWindow &window)
{
    const QString file = QDir::temp().filePath(QStringLiteral("hunk-smoke.png"));
    window.repaint();
    window.grab().save(file);
    qInfo().noquote() << file;
}

bool waitRendered(DiffCanvas *canvas, const QString &path)
{
    if (!canvas->hasFile(path))
        return false;
    canvas->setRendered(path, true);
    for (int step = 0; step < 400; ++step) {
        QApplication::processEvents();
        if (canvas->renderedReady(path))
            return true;
        QThread::msleep(50);
    }
    return false;
}

bool checkRendered(DiffCanvas *canvas)
{
    // Every rendered file that is in the changeset must finish; waiting for one must
    // not mask another that hangs.
    bool any = false;
    bool ok = true;
    for (const QString &path : {QStringLiteral("README.md"), QStringLiteral(".cursorrules")}) {
        if (!canvas->hasFile(path))
            continue;
        any = true;
        ok = waitRendered(canvas, path) && ok;
    }
    if (!ok)
        qCritical() << "rendered markdown did not finish";
    return !any || ok;
}

void finishSmoke(MainWindow &window, QApplication &app, bool ok)
{
    auto *canvas = window.findChild<DiffCanvas *>();
    const QString previousClip = QGuiApplication::clipboard()->text();
    const bool commentsOk = !ok || checkComments(window);
    const bool renderedOk = !ok || (canvas && checkRendered(canvas));
    QGuiApplication::clipboard()->setText(previousClip);
    saveShot(window);
    const int code = ok && commentsOk && renderedOk ? 0 : 1;
    window.close();
    app.exit(code);
}

} // namespace

void scheduleSmoke(MainWindow &window, QApplication &app)
{
    QObject::connect(&window, &MainWindow::loaded, &app, [&window, &app](bool ok) {
        QTimer::singleShot(200, &app, [&window, &app, ok]() { finishSmoke(window, app, ok); });
    });
}
