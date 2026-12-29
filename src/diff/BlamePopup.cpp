// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlamePopup.hpp"

#include "BlameMark.hpp"
#include "DiffColors.hpp"

#include <QEnterEvent>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGuiApplication>
#include <QLabel>
#include <QPalette>
#include <QScreen>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace {

constexpr int kTipW = 480;
constexpr int kChromeH = 88;

void tipStyle(QFrame *frame, QFrame *body)
{
    QPalette pal = frame->palette();
    pal.setColor(QPalette::Window, kHeaderBg);
    frame->setPalette(pal);
    frame->setStyleSheet(
        QStringLiteral("BlamePopup { background: %1; border: 1px solid %2; }").arg(kHeaderBg.name(), kLine.name()));
    body->setStyleSheet(QStringLiteral("background: %1;").arg(kEmpty.name()));
}

QLabel *tipLabel(QWidget *parent, const QColor &color)
{
    auto *label = new QLabel(parent);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    label->setStyleSheet(QStringLiteral("color: %1; background: transparent; padding: 0 12px;").arg(color.name()));
    return label;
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

void tipFonts(QLabel *head, QLabel *commit, const QFont &font)
{
    QFont title = font;
    title.setWeight(QFont::DemiBold);
    head->setFont(title);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPixelSize(qMax(1, QFontInfo(font).pixelSize()));
    commit->setFont(mono);
}

QFrame *stackTip(QWidget *parent, QLabel *head, QLabel *mail, QLabel *commit, QFrame *rule, QTextBrowser *text)
{
    auto *body = new QFrame(parent);
    auto *inner = new QVBoxLayout(body);
    inner->setContentsMargins(12, 8, 12, 10);
    inner->addWidget(text);
    auto *layout = new QVBoxLayout(parent);
    layout->setContentsMargins(0, 10, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(head);
    layout->addWidget(mail);
    layout->addWidget(commit);
    layout->addWidget(rule);
    layout->addWidget(body);
    return body;
}

} // namespace

BlamePopup::BlamePopup(QWidget *parent)
    : QFrame(parent)
{
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_ShowWithoutActivating);
    m_head = tipLabel(this, kText);
    m_mail = tipLabel(this, kMuted);
    m_commit = tipLabel(this, kMuted);
    tipFonts(m_head, m_commit, font());
    m_rule = blameRule(this);
    m_text = blameBrowser(this);
    m_body = stackTip(this, m_head, m_mail, m_commit, m_rule, m_text);
}

void BlamePopup::present(const BlameLine &line, const QPoint &global)
{
    tipStyle(this, m_body);
    m_head->setText(line.head);
    m_mail->setText(line.mail);
    m_mail->setVisible(!line.mail.isEmpty());
    m_commit->setText(shortHash(line.hash));
    m_commit->setVisible(!m_commit->text().isEmpty());
    fitMessage(line.summary, global);
    move(blamePlace(global, size()));
    show();
}

void BlamePopup::fitMessage(const QString &message, const QPoint &global)
{
    showBlameMarkdown(m_text, m_rule, message, kTipW, blameMaxH(global));
    m_body->setVisible(!message.isEmpty());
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
