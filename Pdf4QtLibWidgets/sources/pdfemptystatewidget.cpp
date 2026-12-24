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

#include "pdfemptystatewidget.h"
#include "pdfmoderntheme.h"

#include <QEvent>
#include <QLabel>
#include <QAction>
#include <QPainter>
#include <QBoxLayout>
#include <QPushButton>
#include <QApplication>

#include "pdfdbgheap.h"

namespace pdf
{

PDFEmptyStateWidget::PDFEmptyStateWidget(const QString& title, const QString& description, QWidget* parent) :
    BaseClass(parent)
{
    setObjectName("welcomePage");

    // The page covers the parent, but it is not an obstacle for it
    setCursor(Qt::ArrowCursor);

    QVBoxLayout* pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(24, 24, 24, 24);
    pageLayout->setSpacing(0);
    pageLayout->addStretch(2);

    QLabel* iconLabel = new QLabel(this);
    iconLabel->setPixmap(QApplication::windowIcon().pixmap(QSize(72, 72), devicePixelRatioF()));
    pageLayout->addWidget(iconLabel, 0, Qt::AlignHCenter);
    pageLayout->addSpacing(14);

    QLabel* titleLabel = new QLabel(title, this);
    titleLabel->setObjectName("welcomeTitle");
    pageLayout->addWidget(titleLabel, 0, Qt::AlignHCenter);
    pageLayout->addSpacing(4);

    QLabel* descriptionLabel = new QLabel(description, this);
    descriptionLabel->setObjectName("welcomeText");
    descriptionLabel->setAlignment(Qt::AlignCenter);
    pageLayout->addWidget(descriptionLabel, 0, Qt::AlignHCenter);
    pageLayout->addSpacing(22);

    m_secondaryLayout = new QHBoxLayout();
    m_secondaryLayout->setSpacing(10);
    m_secondaryLayout->setAlignment(Qt::AlignHCenter);
    pageLayout->addLayout(m_secondaryLayout);

    m_primaryLayout = new QHBoxLayout();
    m_primaryLayout->setSpacing(10);
    m_primaryLayout->setAlignment(Qt::AlignHCenter);
    pageLayout->addLayout(m_primaryLayout);
    pageLayout->addSpacing(10);

    m_hintLabel = new QLabel(this);
    m_hintLabel->setObjectName("welcomeText");
    pageLayout->addWidget(m_hintLabel, 0, Qt::AlignHCenter);
    pageLayout->addStretch(3);

    parent->installEventFilter(this);
    setGeometry(parent->rect());
    raise();
}

QPushButton* PDFEmptyStateWidget::addButton(const QString& text, QAction* action, ButtonType type)
{
    const bool isPrimary = type == ButtonType::Primary;

    QPushButton* button = new QPushButton(text, this);
    button->setObjectName(isPrimary ? "welcomeOpenButton" : "welcomeSecondaryButton");
    button->setCursor(Qt::PointingHandCursor);
    connect(button, &QPushButton::clicked, action, &QAction::trigger);

    if (isPrimary)
    {
        // Space between both rows, if both of them are used
        m_primaryLayout->setContentsMargins(0, m_secondaryLayout->isEmpty() ? 0 : 12, 0, 0);
        m_primaryLayout->addWidget(button);
    }
    else
    {
        m_secondaryLayout->addWidget(button);
    }

    return button;
}

void PDFEmptyStateWidget::setHint(const QString& hint)
{
    m_hintLabel->setText(hint);
}

bool PDFEmptyStateWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == parent())
    {
        if (event->type() == QEvent::Resize)
        {
            setGeometry(parentWidget()->rect());
        }
        else if (event->type() == QEvent::ChildAdded)
        {
            raise();
        }
    }

    return BaseClass::eventFilter(watched, event);
}

void PDFEmptyStateWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), PDFModernTheme::getColor(PDFModernTheme::Color::Canvas));
}

void PDFEmptyStateWidget::showEvent(QShowEvent* event)
{
    BaseClass::showEvent(event);

    // Scrolling of the parent moves also hidden widgets
    setGeometry(parentWidget()->rect());
}

}   // namespace pdf
