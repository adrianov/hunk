// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainSeen.hpp"

#include "DiffColors.hpp"
#include "MainWindow.hpp"

#include <QPainter>
#include <QStyledItemDelegate>
#include <QTreeWidget>

QString MainWindow::fileTip(const QTreeWidgetItem *item) const
{
    const int file = item->data(0, Qt::UserRole).toInt();
    if (file < 0 || file >= m_doc.files.size())
        return item->toolTip(0);
    const FileDiff &diff = m_doc.files.at(file);
    QString tip = diff.title();
    if (const QString when = diff.lifeTip(); !when.isEmpty())
        tip += QLatin1Char('\n') + when;
    if (staleFile(diff, m_seen))
        tip += QStringLiteral("\nChanged since you reviewed it");
    return tip;
}

namespace {

// Numbers grow to the left, leaving the review target and the file extension in place.
int drawCount(QPainter *painter, const QRect &row, int right, const QString &text, const QColor &color)
{
    const int width = qMax(36, painter->fontMetrics().horizontalAdvance(text));
    painter->setPen(color);
    painter->drawText(QRect(right - width, row.top(), width, row.height()), Qt::AlignVCenter | Qt::AlignRight, text);
    return right - width - 8;
}

int drawStats(QPainter *painter, const QRect &row, const QModelIndex &index)
{
    const QVariant adds = index.data(Qt::UserRole + 1);
    if (!adds.isValid())
        return row.right();
    const QString minus = QStringLiteral("−%1").arg(index.data(Qt::UserRole + 2).toInt());
    const int right = drawCount(painter, row, row.right(), minus, kDelFg);
    return drawCount(painter, row, right, QStringLiteral("+%1").arg(adds.toInt()), kAddFg);
}

void paintFileText(QPainter *painter, const QStyleOptionViewItem &opt, QRect row, const QModelIndex &index)
{
    painter->setClipRect(row, Qt::IntersectClip);
    painter->setFont(opt.font);
    row.setRight(drawStats(painter, row, index));
    painter->setPen(opt.palette.color(QPalette::Text));
    const QString name = opt.fontMetrics.elidedText(opt.text, Qt::ElideMiddle, qMax(0, row.width()));
    painter->drawText(row, Qt::AlignVCenter | Qt::AlignLeft, name);
}

bool checkHot(const QStyleOptionViewItem &opt, const QModelIndex &index)
{
    return opt.widget && opt.widget->property("checkHot").value<quintptr>() == quintptr(index.internalPointer());
}

void paintRowFace(QPainter *painter, const QStyleOptionViewItem &opt)
{
    const bool selected = opt.state.testFlag(QStyle::State_Selected);
    if (opt.backgroundBrush.style() != Qt::NoBrush && !selected) {
        painter->fillRect(opt.rect, opt.backgroundBrush);
        return;
    }
    if (!selected && !opt.state.testFlag(QStyle::State_MouseOver))
        return;
    QColor tint = kAccent;
    tint.setAlpha(selected ? 38 : 18);
    painter->fillRect(opt.rect, opt.palette.base());
    painter->fillRect(opt.rect, tint);
    if (selected)
        painter->fillRect(opt.rect.left(), opt.rect.top(), 3, opt.rect.height(), kAccent);
}

class SeenRow : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const override
    {
        return QSize(0, qMax(28, option.fontMetrics.height() + 12));
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt(option);
        initStyleOption(&opt, index);
        const bool file = index.data(Qt::UserRole).toInt() >= 0;
        const QRect check = fileCheckRect(opt.rect);
        QRect text = opt.rect.adjusted(8, 0, -10, 0);
        if (file)
            text.setRight(check.left() - 8);
        paintRowFace(painter, opt);
        painter->save();
        paintFileText(painter, opt, text, index);
        painter->restore();
        if (file)
            paintReviewCheck(painter, check, checkHot(opt, index), opt.state.testFlag(QStyle::State_Selected), kFile);
    }
};

} // namespace

QRect fileCheckRect(const QRect &row)
{
    constexpr int side = 22;
    return QRect(row.right() - 8 - side, row.top() + (row.height() - side) / 2, side, side);
}

void installSeenRows(QTreeWidget *tree)
{
    tree->setItemDelegate(new SeenRow(tree));
}
