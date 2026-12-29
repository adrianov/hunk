// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlamePopup.hpp"

#include "BlameMark.hpp"
#include "DiffColors.hpp"

#include <QDateTime>
#include <QEnterEvent>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGridLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QPainter>
#include <QScreen>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace {

constexpr int kTextW = 480;
constexpr int kInset = 14;
constexpr int kPad = 10;
constexpr int kGap = 2 * kPad + 1;

QLabel *tipLabel(QGridLayout *grid, int row, int column)
{
    auto *label = new QLabel;
    label->setTextFormat(Qt::PlainText);
    label->setAlignment(Qt::AlignVCenter | (column ? Qt::AlignRight : Qt::AlignLeft));
    grid->addWidget(label, row, column);
    return label;
}

int fitAxis(int cursor, int size, int low, int high, int gap)
{
    const int at = cursor + gap;
    if (at + size <= high)
        return at;
    return qMax(low, cursor - size - gap);
}

void tipFonts(QLabel *author, QLabel *commit, const QFont &font)
{
    QFont title = font;
    title.setWeight(QFont::DemiBold);
    author->setFont(title);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPixelSize(QFontInfo(font).pixelSize());
    commit->setFont(mono);
}

} // namespace

BlamePopup::BlamePopup(QWidget *parent)
    : QFrame(parent, Qt::Tool | Qt::FramelessWindowHint)
    , m_header(new QGridLayout)
    , m_author(tipLabel(m_header, 0, 0))
    , m_mail(tipLabel(m_header, 1, 0))
    , m_time(tipLabel(m_header, 0, 1))
    , m_commit(tipLabel(m_header, 1, 1))
    , m_text(blameBrowser(this))
{
    setAttribute(Qt::WA_ShowWithoutActivating);
    m_text->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_text, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        copyMenu(m_text->mapToGlobal(pos));
    });
    m_header->setColumnStretch(0, 1);
    m_header->setHorizontalSpacing(12);
    m_header->setVerticalSpacing(3);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(kInset, kPad, kInset, kPad);
    layout->setSpacing(kGap);
    layout->addLayout(m_header);
    layout->addWidget(m_text);
}

int BlamePopup::setRevision(const BlameLine &line)
{
    const auto time = QDateTime::fromSecsSinceEpoch(line.time);
    setBlameLabel(m_time, time.toString(QStringLiteral("dd.MM.yy HH:mm")), kMuted);
    setBlameLabel(m_commit, isWorkHash(line.hash) ? QString() : line.hash.left(8), kText);
    return qMax(m_time->sizeHint().width(), m_commit->sizeHint().width());
}

void BlamePopup::fillHeader(const BlameLine &line)
{
    tipFonts(m_author, m_commit, font());
    const int room = kTextW - m_header->horizontalSpacing() - setRevision(line);
    setBlameLabel(m_author, line.newest ? line.author + QStringLiteral(" *") : line.author, kFile, room);
    setBlameLabel(m_mail, line.mail, kMuted, room);
    m_header->invalidate();
}

void BlamePopup::present(const BlameLine &line, const QPoint &global)
{
    m_line = line;
    fillHeader(line);
    const auto *target = QGuiApplication::screenAt(global);
    const QRect area = (target ? target : screen())->availableGeometry();
    fitMessage(line.summary, qMax(area.bottom() - global.y(), global.y() - area.top()) - 18);
    place(global, area);
    show();
    update();
}

void BlamePopup::place(const QPoint &global, const QRect &area)
{
    const int x = fitAxis(global.x(), width(), area.left(), area.right(), 14);
    const int y = fitAxis(global.y(), height(), area.top(), area.bottom(), 18);
    move(x, y);
}

void BlamePopup::fitMessage(const QString &message, int space)
{
    const bool body = !message.isEmpty();
    m_text->setVisible(body);
    const QSize header = m_header->sizeHint();
    const int wide = body ? kTextW : header.width();
    int high = header.height() + 2 * kPad;
    if (body) {
        high += kGap;
        showBlameMarkdown(m_text, message, wide, qMax(1, space - high));
        high += m_text->height();
    }
    setFixedSize(wide + 2 * kInset, high);
}

void BlamePopup::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const int header = m_header->geometry().height() + 2 * kPad;
    const int wide = width();
    painter.fillRect(rect(), kBg);
    painter.fillRect(0, 0, wide, header, kHeaderBg);
    painter.fillRect(0, 0, 3, header, kAccent);
    painter.setPen(kLine);
    painter.drawLine(0, header, wide, header);
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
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
    if (!m_menu && onLeave)
        onLeave();
}

