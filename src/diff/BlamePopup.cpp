// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlamePopup.hpp"

#include "DiffColors.hpp"

#include <QEnterEvent>
#include <QGuiApplication>
#include <QLabel>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

namespace {

constexpr int kTipW = 440;
constexpr int kChromeH = 72;

void tipStyle(QFrame *frame)
{
    frame->setStyleSheet(QStringLiteral("BlamePopup { background: %1; border: 1px solid %2; }").arg(kBg.name(), kLine.name()));
}

QLabel *tipLabel(QWidget *parent, const QColor &color)
{
    auto *label = new QLabel(parent);
    label->setWordWrap(true);
    label->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(color.name()));
    return label;
}

QScrollArea *messageScroll(QLabel *text, QWidget *parent)
{
    auto *scroll = new QScrollArea(parent);
    scroll->setWidget(text);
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

QString shortHash(const QString &hash)
{
    if (hash.isEmpty() || hash.startsWith(QLatin1String("0000000")))
        return {};
    return hash.left(8);
}

int fitAxis(int cursor, int size, int low, int high, int gap)
{
    const int at = cursor + gap;
    if (at + size <= high)
        return at;
    return qMax(low, cursor - size - gap);
}

QRect blameScreen(const QPoint &global)
{
    const QScreen *screen = QGuiApplication::screenAt(global);
    return screen ? screen->availableGeometry() : QRect();
}

int blameMaxH(const QPoint &global)
{
    const QRect area = blameScreen(global);
    if (area.isNull())
        return 360;
    const int below = area.bottom() - global.y() - 18 - kChromeH;
    const int above = global.y() - area.top() - 18 - kChromeH;
    return qMax(120, qMax(below, above));
}

QPoint blamePlace(const QPoint &global, const QSize &size)
{
    const QRect area = blameScreen(global);
    if (area.isNull())
        return global + QPoint(14, 18);
    return QPoint(fitAxis(global.x(), size.width(), area.left(), area.right(), 14),
                  fitAxis(global.y(), size.height(), area.top(), area.bottom(), 18));
}

void sizeMessage(QLabel *text, QScrollArea *scroll, const QString &message, int high)
{
    text->setText(message);
    scroll->setVisible(!message.isEmpty());
    const int wide = kTipW - scroll->verticalScrollBar()->sizeHint().width();
    text->setFixedWidth(wide);
    const int textH = text->heightForWidth(wide);
    text->setFixedHeight(textH);
    scroll->setFixedSize(kTipW, message.isEmpty() ? 0 : qMin(textH, high));
    scroll->verticalScrollBar()->setValue(0);
}

} // namespace

BlamePopup::BlamePopup(QWidget *parent)
    : QFrame(parent)
{
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_ShowWithoutActivating);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(4);
    m_head = tipLabel(this, kText);
    m_mail = tipLabel(this, kMuted);
    m_commit = tipLabel(this, kMuted);
    m_text = tipLabel(nullptr, kText);
    m_scroll = messageScroll(m_text, this);
    layout->addWidget(m_head);
    layout->addWidget(m_mail);
    layout->addWidget(m_commit);
    layout->addWidget(m_scroll);
}

void BlamePopup::present(const BlameLine &line, const QPoint &global)
{
    tipStyle(this);
    m_head->setText(line.label);
    m_mail->setText(line.mail);
    m_mail->setVisible(!line.mail.isEmpty());
    const QString hash = shortHash(line.hash);
    m_commit->setText(hash);
    m_commit->setVisible(!hash.isEmpty());
    fitMessage(line.summary, global);
    move(blamePlace(global, size()));
    show();
}

void BlamePopup::fitMessage(const QString &message, const QPoint &global)
{
    sizeMessage(m_text, m_scroll, message, blameMaxH(global));
    adjustSize();
}

void BlamePopup::enterEvent(QEnterEvent *event)
{
    QFrame::enterEvent(event);
    if (onEnter)
        onEnter();
}

void BlamePopup::leaveEvent(QEvent *event)
{
    QFrame::leaveEvent(event);
    if (onLeave)
        onLeave();
}
