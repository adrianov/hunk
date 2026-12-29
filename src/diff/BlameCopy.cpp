// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlamePopup.hpp"

#include "GitBlame.hpp"

#include <QAction>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QMenu>

QString blameClip(const BlameLine &line, bool message)
{
    if (line.hash.isEmpty() || isWorkHash(line.hash))
        return {};
    if (!message || line.summary.isEmpty())
        return line.hash;
    return line.hash + QStringLiteral("\n\n") + line.summary;
}

void blameCopyAt(QWidget *host, const BlameLine &line, const QPoint &global)
{
    const QString revision = blameClip(line, false);
    if (revision.isEmpty())
        return;
    QMenu menu(host);
    menu.addAction(QStringLiteral("Copy Revision"));
    menu.addAction(QStringLiteral("Copy Revision and Description"));
    QAction *picked = menu.exec(global);
    if (!picked)
        return;
    const bool message = picked->text() == QLatin1String("Copy Revision and Description");
    QGuiApplication::clipboard()->setText(blameClip(line, message));
}

void BlamePopup::contextMenuEvent(QContextMenuEvent *event)
{
    copyMenu(event->globalPos());
}

void BlamePopup::copyMenu(const QPoint &global)
{
    if (blameClip(m_line, false).isEmpty())
        return;
    m_menu = true;
    blameCopyAt(this, m_line, global);
    m_menu = false;
    if (onLeave && !rect().contains(mapFromGlobal(QCursor::pos())))
        onLeave();
}
