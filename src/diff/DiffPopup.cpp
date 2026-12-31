// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffPopup.hpp"

#include "DefPane.hpp"
#include "DiffColors.hpp"
#include "DiffDetail.hpp"

#include <QEnterEvent>
#include <QGuiApplication>
#include <QLabel>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

namespace {

QString defCode(const LangDef &def)
{
    QString text;
    if (!def.body.isEmpty() && def.body.trimmed().startsWith(def.signature.trimmed()))
        text = def.body; // The body opens with the signature line itself.
    else {
        text = def.signature;
        if (!def.body.isEmpty())
            text += QLatin1Char('\n') + def.body;
    }
    return dedent(text);
}

void tipStyle(QFrame *frame)
{
    frame->setStyleSheet(QStringLiteral("DefPopup { background: %1; border: 1px solid %2; }").arg(kBg.name(), kLine.name()));
}

int fitAxis(int cursor, int size, int low, int high, int gap)
{
    const int at = cursor + gap;
    if (at + size <= high)
        return at;
    return qMax(low, cursor - size - gap);
}

QPoint fitPoint(const QPoint &global, const QSize &size, const QRect &area)
{
    if (area.isNull())
        return global + QPoint(14, 18);
    return QPoint(fitAxis(global.x(), size.width(), area.left(), area.right(), 14),
                  fitAxis(global.y(), size.height(), area.top(), area.bottom(), 18));
}

// Room for the path label and layout margins around the code pane.
constexpr int kChromeH = 48;

QRect screenArea(const QPoint &global)
{
    const QScreen *screen = QGuiApplication::screenAt(global);
    return screen ? screen->availableGeometry() : QRect();
}

int codeMaxH(const QPoint &global, const QRect &area)
{
    if (area.isNull())
        return 480;
    const int below = area.bottom() - global.y() - 18 - kChromeH;
    const int above = global.y() - area.top() - 18 - kChromeH;
    return qMax(160, qMax(below, above));
}

QScrollArea *codeScroll(QWidget *pane, QWidget *parent)
{
    auto *scroll = new QScrollArea(parent);
    scroll->setWidget(pane);
    scroll->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(false);
    scroll->setFocusPolicy(Qt::WheelFocus);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
    scroll->viewport()->setAutoFillBackground(false);
    return scroll;
}

QString placeText(const LangDef &def, const QString &from)
{
    const QString line = QString::number(def.line);
    // A whole-module popup opens the file itself; there is no line to name.
    const QString at = def.whole ? QString() : QLatin1Char(':') + line;
    const QString place = def.path == from ? QStringLiteral("Same file:") + line : def.path + at;
    return def.prior ? place + QStringLiteral(" (previous)") : place;
}

} // namespace

DefPopup::DefPopup(QWidget *parent)
    : QFrame(parent)
{
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_ShowWithoutActivating);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);
    m_path = new QLabel(this);
    m_path->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_pane = new DefPane;
    m_scroll = codeScroll(m_pane, this);
    layout->addWidget(m_path);
    layout->addWidget(m_scroll);
}

void DefPopup::present(const LangDef &def, const QFont &font, const QPoint &global, const QString &from)
{
    tipStyle(this);
    const bool here = def.path == from;
    m_path->setText(placeText(def, from));
    m_path->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg((here ? kText : kMuted).name()));
    fitPane(font, def, global);
    place(global);
    show();
}

void DefPopup::fitPane(const QFont &font, const LangDef &def, const QPoint &global)
{
    const int cap = codeMaxH(global, screenArea(global));
    const int barW = m_scroll->verticalScrollBar()->sizeHint().width();
    m_pane->showDef(noteText(def.comment), defCode(def), def.path, font, cap, barW);
    const int paneH = m_pane->height();
    m_scroll->setFixedSize(m_pane->width() + (paneH > cap ? barW : 0), qMin(paneH, cap));
    m_scroll->verticalScrollBar()->setValue(0);
    adjustSize();
}

void DefPopup::place(const QPoint &global)
{
    move(fitPoint(global, size(), screenArea(global)));
}

void DefPopup::enterEvent(QEnterEvent *event)
{
    QFrame::enterEvent(event);
    if (onEnter)
        onEnter();
}

void DefPopup::leaveEvent(QEvent *event)
{
    QFrame::leaveEvent(event);
    if (onLeave)
        onLeave();
}
