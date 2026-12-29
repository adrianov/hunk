// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainRef.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QCompleter>
#include <QContextMenuEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QStyleOptionComboBox>
#include <QTimer>

void showMatches(QComboBox *box, const QString &prefix)
{
    QCompleter *found = box->completer();
    QAbstractItemView *popup = found->popup();
    popup->setPalette(box->palette());
    popup->viewport()->setPalette(box->palette());
    found->setCompletionPrefix(prefix);
    found->complete({0, 0, box->maximumWidth(), box->height()});
}

class RefPress : public QObject {
public:
    explicit RefPress(QComboBox *box)
        : QObject(box)
        , m_box(box)
    {
        connect(box->lineEdit(), &QLineEdit::editingFinished, this, [this] {
            if (m_open)
                m_saved = m_box->currentText();
        });
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::ContextMenu)
            return refFieldMenu(m_box->lineEdit(), static_cast<QContextMenuEvent *>(event)->globalPos());
        if (trackEdit(event))
            return true;
        if (watched != m_box)
            return editPress(watched, event);
        if (event->type() == QEvent::FocusOut && listShown())
            return true;
        return arrowPress(event);
    }

private:
    bool onArrow(const QPoint &pos) const
    {
        QStyleOptionComboBox option;
        option.initFrom(m_box);
        option.editable = true;
        option.subControls = QStyle::SC_All;
        return m_box->style()
            ->subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxArrow, m_box)
            .contains(pos);
    }

    bool arrowPress(QEvent *event)
    {
        if (event->type() != QEvent::MouseButtonPress)
            return false;
        auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton || !onArrow(mouse->position().toPoint()))
            return false;
        m_box->lineEdit()->setFocus();
        m_box->lineEdit()->selectAll();
        showMatches(m_box, QString());
        return true;
    }

    bool trackEdit(QEvent *event)
    {
        const auto type = event->type();
        if (type == QEvent::FocusIn)
            remember();
        else if (type == QEvent::FocusOut && !listShown()
                 && static_cast<const QFocusEvent *>(event)->reason() != Qt::PopupFocusReason)
            m_open = false;
        else if (type == QEvent::KeyPress && static_cast<const QKeyEvent *>(event)->key() == Qt::Key_Escape)
            return cancelEdit();
        return false;
    }

    bool listShown() const
    {
        const QCompleter *found = m_box->completer();
        return found && found->popup()->isVisible();
    }

    void remember()
    {
        if (m_open)
            return;
        m_saved = m_box->currentText();
        m_open = true;
    }

    bool cancelEdit()
    {
        if (!m_open)
            return false;
        QLineEdit *edit = m_box->lineEdit();
        if (QCompleter *found = m_box->completer())
            found->popup()->hide();
        edit->setText(m_saved);
        edit->deselect();
        edit->setToolTip(m_saved);
        m_open = false;
        edit->clearFocus();
        return true;
    }

    bool editPress(QObject *watched, QEvent *event)
    {
        // Qt still delivers this press to the filter, then drops it, so the text would stay selected.
        if (!m_box->isEnabled())
            return holdStill(event);
        if (event->type() != QEvent::MouseButtonPress || m_box->hasFocus())
            return false;
        if (static_cast<const QMouseEvent *>(event)->button() != Qt::LeftButton)
            return false;
        QTimer::singleShot(0, static_cast<QLineEdit *>(watched), &QLineEdit::selectAll);
        return false;
    }

    bool holdStill(QEvent *event)
    {
        const auto type = event->type();
        if (type != QEvent::MouseButtonPress && type != QEvent::MouseButtonRelease && type != QEvent::MouseButtonDblClick)
            return false;
        if (QLineEdit *edit = m_box->lineEdit())
            edit->deselect();
        return true;
    }

    QComboBox *m_box;
    QString m_saved;
    bool m_open = false;
};

void tuneRefPopup(QCompleter *found)
{
    found->setModelSorting(QCompleter::UnsortedModel);
    found->setCaseSensitivity(Qt::CaseInsensitive);
    found->setFilterMode(Qt::MatchContains);
    found->setCompletionMode(QCompleter::PopupCompletion);
    found->setMaxVisibleItems(24);
    QAbstractItemView *popup = found->popup();
    popup->setFocusPolicy(Qt::NoFocus);
    popup->setAttribute(Qt::WA_ShowWithoutActivating);
    popup->setWindowFlag(Qt::WindowDoesNotAcceptFocus);
    popup->setTextElideMode(Qt::ElideNone);
    armRefList(popup);
    popup->setAutoFillBackground(true);
    popup->viewport()->setAutoFillBackground(true);
}

void setRefEnabled(QComboBox *box, bool on)
{
    box->setEnabled(on);
    if (!on && box->lineEdit())
        box->lineEdit()->deselect();
}

void watchRefFilter(QComboBox *box)
{
    tuneRefPopup(box->completer());
    QLineEdit *edit = box->lineEdit();
    edit->show();
    edit->setCursor(Qt::IBeamCursor);
    auto *press = new RefPress(box);
    edit->installEventFilter(press);
    box->installEventFilter(press);
    // Let Qt finish its field-width completion before fitting the list to the longest ref.
    QObject::connect(edit, &QLineEdit::textEdited, box, [box](const QString &text) {
        if (box->hasFocus() && box->currentText() == text)
            showMatches(box, text);
    }, Qt::QueuedConnection);
    showRefText(box);
}
