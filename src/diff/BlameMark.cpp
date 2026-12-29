// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlameMark.hpp"

#include "DiffColors.hpp"

#include <QLabel>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextLayout>
#include <QVector>

namespace {

// QLabel wraps at spaces only. An email or a single long name may have none.
QString wrapLabel(const QString &text, const QFont &font, int width)
{
    QTextLayout layout(text, font);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);
    QStringList lines;
    layout.beginLayout();
    for (auto line = layout.createLine(); line.isValid(); line = layout.createLine()) {
        line.setLineWidth(width);
        lines.append(text.mid(line.textStart(), line.textLength()));
    }
    layout.endLayout();
    return lines.join(QLatin1Char('\n'));
}

int blockGap(const QTextBlock &block, const QTextBlockFormat &format)
{
    const auto prev = block.previous();
    if (!prev.isValid())
        return 0;
    if (const auto *list = block.textList(); list && list == prev.textList())
        return 2;
    const auto prevFormat = prev.blockFormat();
    if (format.nonBreakableLines() && prevFormat.hasProperty(QTextFormat::BlockCodeLanguage))
        return 0;
    if (format.headingLevel())
        return 12;
    return prevFormat.headingLevel() ? 4 : 8;
}

// Qt scales Markdown headings up to twice the body size. Use weight and space instead.
void styleTitle(QTextCursor cursor)
{
    QTextCharFormat title;
    title.setProperty(QTextFormat::FontSizeAdjustment, 0);
    title.setFontWeight(QFont::DemiBold);
    cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    cursor.mergeCharFormat(title);
}

void styleBlock(const QTextBlock &block)
{
    QTextCursor cursor(block);
    auto format = block.blockFormat();
    const bool subject = !block.position() && !block.textList() && !format.nonBreakableLines();
    format.setTopMargin(blockGap(block, format));
    format.setLineHeight(125, QTextBlockFormat::ProportionalHeight);
    format.setNonBreakableLines(false);
    cursor.setBlockFormat(format);
    if (format.headingLevel() || subject)
        styleTitle(cursor);
}

struct LinkBit {
    int start = 0;
    int end = 0;
    QString href;
};

void takeLink(QVector<LinkBit> *links, const QTextFragment &frag)
{
    const QString href = frag.charFormat().anchorHref();
    if (href.isEmpty())
        return;
    const int start = frag.position();
    const int end = start + frag.length();
    auto *last = links->isEmpty() ? nullptr : &links->last();
    if (last && last->href == href && last->end == start)
        last->end = end;
    else
        links->push_back({start, end, href});
}

void styleLink(QTextDocument *doc, const LinkBit &link)
{
    QTextCursor cursor(doc);
    cursor.setPosition(link.start);
    cursor.setPosition(link.end, QTextCursor::KeepAnchor);
    QTextCharFormat ink;
    ink.setForeground(kFile);
    cursor.mergeCharFormat(ink);
    if (cursor.selectedText() == link.href)
        return;
    cursor.clearSelection();
    ink.setForeground(kMuted);
    cursor.insertText(QStringLiteral(" (%1)").arg(link.href), ink);
}

void fillMessage(QTextDocument *doc, const QString &message)
{
    doc->setLayoutEnabled(false);
    doc->setMarkdown(message);
    QVector<LinkBit> links;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        styleBlock(block);
        for (auto it = block.begin(); !it.atEnd(); ++it)
            takeLink(&links, it.fragment());
    }
    for (auto it = links.crbegin(); it != links.crend(); ++it)
        styleLink(doc, *it);
    doc->setLayoutEnabled(true);
}

void fitMessage(QTextBrowser *text, int wide, int high)
{
    text->setLineWrapColumnOrWidth(wide);
    const int height = qCeil(text->document()->size().height());
    text->setFixedSize(wide, qMin(height, high));
    if (height > high)
        text->setLineWrapColumnOrWidth(wide - text->verticalScrollBar()->sizeHint().width());
    // On first show Qt scrolls to the cursor, even if the scrollbar was reset.
    text->moveCursor(QTextCursor::Start);
}

} // namespace

void setBlameLabel(QLabel *label, const QString &text, const QColor &ink, int width)
{
    label->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(ink.name()));
    label->setText(width > 0 ? wrapLabel(text, label->font(), width) : text);
    label->setVisible(!text.isEmpty());
}

QTextBrowser *blameBrowser(QWidget *parent)
{
    auto *text = new QTextBrowser(parent);
    text->setOpenExternalLinks(true);
    text->setFocusPolicy(Qt::WheelFocus);
    text->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    text->setLineWrapMode(QTextEdit::FixedPixelWidth);
    auto *doc = text->document();
    doc->setIndentWidth(20);
    doc->setDocumentMargin(0);
    return text;
}

void showBlameMarkdown(QTextBrowser *text, const QString &message, int wide, int high)
{
    text->setStyleSheet(QStringLiteral("QTextBrowser { background: %1; color: %2; border: none; }")
                            .arg(kBg.name(), kText.name()));
    fillMessage(text->document(), message);
    fitMessage(text, wide, high);
}
