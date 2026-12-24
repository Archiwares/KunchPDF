// MIT License
//
// Copyright (c) 2018-2026 Jakub Melka and Contributors
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include "pdfactioncombobox.h"
#include "pdfwidgetutils.h"

#include <QLineEdit>
#include <QStandardItemModel>
#include <QSortFilterProxyModel>
#include <QCompleter>
#include <QAbstractItemView>
#include <QKeyEvent>
#include <QPointer>
#include <QSignalBlocker>

namespace pdfviewer
{

PDFActionComboBox::PDFActionComboBox(QWidget* parent) :
    BaseClass(parent),
    m_model(nullptr)
{
    setPlaceholderText(tr("Find action..."));
    setClearButtonEnabled(true);
    setMinimumWidth(pdf::PDFWidgetUtils::scaleDPI_x(this, DEFAULT_WIDTH));

    m_model = new QStandardItemModel(this);

    QCompleter* completer = new QCompleter(m_model, this);
    setFocusPolicy(Qt::StrongFocus);
    setCompleter(completer);

    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setCompletionColumn(0);
    completer->setCompletionRole(Qt::DisplayRole);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setModelSorting(QCompleter::CaseInsensitivelySortedModel);
    completer->setWrapAround(false);
    completer->setMaxVisibleItems(20);

    connect(completer, QOverload<const QModelIndex&>::of(&QCompleter::activated), this, [this](const QModelIndex& index)
    {
        executeAction(index.data(Qt::UserRole).value<QAction*>());
    });
    connect(this, &QLineEdit::editingFinished, this, &QLineEdit::clear, Qt::QueuedConnection);

    // Popup is updated by the completer after the signal is emitted
    connect(this, &QLineEdit::textEdited, this, &PDFActionComboBox::selectSuggestedAction, Qt::QueuedConnection);
}

QSize PDFActionComboBox::sizeHint() const
{
    QSize sizeHint = BaseClass::sizeHint();
    sizeHint.setWidth(pdf::PDFWidgetUtils::scaleDPI_x(this, DEFAULT_WIDTH));
    return sizeHint;
}

QSize PDFActionComboBox::minimumSizeHint() const
{
    QSize sizeHint = BaseClass::minimumSizeHint();
    sizeHint.setWidth(pdf::PDFWidgetUtils::scaleDPI_x(this, DEFAULT_WIDTH));
    return sizeHint;
}

void PDFActionComboBox::addQuickFindAction(QAction* action)
{
    if (std::find(m_actions.begin(), m_actions.end(), action) == m_actions.end())
    {
        m_actions.push_back(action);
        connect(action, &QAction::changed, this, &PDFActionComboBox::onActionChanged);
        updateAction(action);
    }
}

bool PDFActionComboBox::event(QEvent* event)
{
    if (event->type() == QEvent::ShortcutOverride)
    {
        QKeyEvent* keyEvent = dynamic_cast<QKeyEvent*>(event);
        switch (keyEvent->key())
        {
        case Qt::Key_Down:
        case Qt::Key_Up:
            event->accept();
            return true;
        }
    }

    if (event->type() == QEvent::KeyPress)
    {
        QKeyEvent* keyEvent = dynamic_cast<QKeyEvent*>(event);

        // Redirect up and down arrows to the completer
        switch (keyEvent->key())
        {
        case Qt::Key_Down:
        case Qt::Key_Up:
        {
            if (completer())
            {
                if (completer()->popup()->isVisible())
                {
                    QCoreApplication::sendEvent(completer()->popup(), event);
                }
                else
                {
                    completer()->complete();
                }
            }
            return true;
        }

        case Qt::Key_Enter:
        case Qt::Key_Return:
            executeAction(getActionFromText());
            event->accept();
            return true;

        default:
            break;
        }
    }

    return BaseClass::event(event);
}

void PDFActionComboBox::onActionChanged()
{
    QAction* action = qobject_cast<QAction*>(sender());
    updateAction(action);
}

void PDFActionComboBox::executeAction(QAction* action)
{
    // Completer writes the text of the selected item to the line edit
    // after this function is called, so the action must be executed later.
    QPointer<QAction> actionPointer(action);
    QMetaObject::invokeMethod(this, [this, actionPointer]()
    {
        clear();
        completer()->setCompletionPrefix(QString());
        completer()->popup()->hide();
        clearFocus();

        if (actionPointer)
        {
            actionPointer->trigger();
        }
    }, Qt::QueuedConnection);
}

QAction* PDFActionComboBox::getActionFromText() const
{
    const QString text = this->text().trimmed();
    if (text.isEmpty())
    {
        return nullptr;
    }

    // Actions are searched in the order of the popup, the first of the equally good matches wins
    QAction* suggestedAction = nullptr;
    MatchQuality suggestedQuality = MatchQuality::None;

    const int rowCount = m_model->rowCount();
    for (int i = 0; i < rowCount; ++i)
    {
        QAction* action = m_model->index(i, 0).data(Qt::UserRole).value<QAction*>();

        if (!action || !action->isEnabled())
        {
            continue;
        }

        const MatchQuality quality = getMatchQuality(getActionText(action), text);
        if (quality > suggestedQuality)
        {
            suggestedAction = action;
            suggestedQuality = quality;
        }
    }

    return suggestedAction;
}

PDFActionComboBox::MatchQuality PDFActionComboBox::getMatchQuality(const QString& actionText, const QString& text)
{
    if (actionText.compare(text, Qt::CaseInsensitive) == 0)
    {
        return MatchQuality::Exact;
    }

    qsizetype position = actionText.indexOf(text, 0, Qt::CaseInsensitive);

    if (position == -1)
    {
        return MatchQuality::None;
    }

    if (position == 0)
    {
        return MatchQuality::StartOfText;
    }

    for (; position != -1; position = actionText.indexOf(text, position + 1, Qt::CaseInsensitive))
    {
        if (!actionText[position - 1].isLetterOrNumber())
        {
            return MatchQuality::StartOfWord;
        }
    }

    return MatchQuality::Contains;
}

void PDFActionComboBox::selectSuggestedAction()
{
    QAbstractItemView* popup = completer()->popup();
    QAction* action = getActionFromText();

    if (!action || !popup->isVisible())
    {
        return;
    }

    const QAbstractItemModel* popupModel = popup->model();
    const int rowCount = popupModel->rowCount();

    for (int i = 0; i < rowCount; ++i)
    {
        const QModelIndex index = popupModel->index(i, 0);
        if (index.data(Qt::UserRole).value<QAction*>() == action)
        {
            // Completer writes the text of the highlighted item to the line edit,
            // which must not happen while the user is typing.
            QSignalBlocker blocker(completer());
            popup->setCurrentIndex(index);
            break;
        }
    }
}

QString PDFActionComboBox::getActionText(const QAction* action)
{
    const QString text = action->text();

    QString result;
    result.reserve(text.size());

    for (qsizetype i = 0; i < text.size(); ++i)
    {
        // Ampersand marks a mnemonic, two ampersands are a single character
        if (text[i] == QChar('&') && ++i == text.size())
        {
            break;
        }

        result += text[i];
    }

    return result;
}

QIcon PDFActionComboBox::getActionIcon(const QAction* action)
{
    if (!action->icon().isNull())
    {
        return action->icon();
    }

    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);
    return QIcon(pixmap);
}

void PDFActionComboBox::updateAction(QAction* action)
{
    if (!action)
    {
        return;
    }

    int actionIndex = findAction(action);
    if (action->isEnabled())
    {
        if (actionIndex == -1)
        {
            QStandardItem* item = new QStandardItem(getActionIcon(action), getActionText(action));
            item->setData(QVariant::fromValue(action), Qt::UserRole);
            m_model->appendRow(item);
        }
        else
        {
            QStandardItem* item = m_model->item(actionIndex);
            item->setIcon(getActionIcon(action));
            item->setText(getActionText(action));
        }
    }
    else
    {
        // Remove action from the model
        if (actionIndex != -1)
        {
            m_model->removeRow(actionIndex);
        }
    }
}

int PDFActionComboBox::findAction(QAction* action)
{
    const int rowCount = m_model->rowCount();

    for (int i = 0; i < rowCount; ++i)
    {
        QModelIndex index = m_model->index(i, 0);
        QAction* currentAction = index.data(Qt::UserRole).value<QAction*>();

        if (currentAction == action)
        {
            return i;
        }
    }

    return -1;
}

}   // namespace pdfviewer
