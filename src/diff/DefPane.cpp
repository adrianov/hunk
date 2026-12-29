// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DefPane.hpp"

#include "DefCode.hpp"
#include "DiffColors.hpp"

#include <QLabel>
#include <QPalette>

namespace {

constexpr int kNoteGap = 8;

void prepMarkdown(QLabel *note)
{
    note->setTextFormat(Qt::MarkdownText);
    note->setWordWrap(true);
    note->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    note->setIndent(8);
    note->setOpenExternalLinks(true);
    note->setStyleSheet(QStringLiteral("background: transparent;"));
    QPalette pal = note->palette();
    pal.setColor(QPalette::WindowText, kText);
    pal.setColor(QPalette::Text, kText);
    pal.setColor(QPalette::Link, kAccent);
    note->setPalette(pal);
}

int markdownWant(QLabel *note, const QString &text)
{
    if (text.isEmpty())
        return 0;
    note->setWordWrap(false);
    note->setText(text);
    return qMax(0, note->sizeHint().width() - 16);
}

void sizeMarkdown(QLabel *note, int wide)
{
    if (!note->isVisible())
        return;
    note->setWordWrap(true);
    note->setFixedWidth(wide);
    note->setFixedHeight(qMax(1, note->heightForWidth(wide)));
}

int paneHigh(const QLabel *note, const DefCode *code)
{
    if (!note->isVisible())
        return code->height();
    return note->height() + kNoteGap + code->height();
}

void stackPane(QLabel *note, DefCode *code, QWidget *pane)
{
    const int noteH = note->isVisible() ? note->height() + kNoteGap : 0;
    note->move(0, 0);
    code->move(0, noteH);
    pane->setFixedSize(code->width(), paneHigh(note, code));
}

} // namespace

DefPane::DefPane(QWidget *parent)
    : QWidget(parent)
{
    m_note = new QLabel(this);
    prepMarkdown(m_note);
    m_code = new DefCode(this);
}

void DefPane::fill(const QFont &font, const QString &path, const QString &note, const QString &code, int cap, int barW)
{
    const int minW = qMin(624, markdownWant(m_note, note));
    m_code->showText(code, path, font, 0, cap, minW);
    sizeMarkdown(m_note, m_code->width());
    if (paneHigh(m_note, m_code) > cap && barW > 0) {
        const int wide = qMax(80, m_code->width() - 16 - barW);
        m_code->showText(code, path, font, 0, cap, qMin(minW, wide), wide);
        sizeMarkdown(m_note, m_code->width());
    }
    stackPane(m_note, m_code, this);
}

void DefPane::showDef(const QString &note, const QString &code, const QString &path, const QFont &font, int cap,
                      int barW)
{
    prepMarkdown(m_note);
    m_note->setVisible(!note.isEmpty());
    fill(font, path, note, code, cap, barW);
}
