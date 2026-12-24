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

#include "launchapplicationwidget.h"
#include "ui_launchapplicationwidget.h"

LaunchApplicationWidget::LaunchApplicationWidget(const QIcon& icon, const QString& title, const QString& description, QWidget* parent)
    : QPushButton(parent)
    , ui(new Ui::LaunchApplicationWidget)
{
    ui->setupUi(this);

    ui->iconLabel->setPixmap(icon.pixmap(QSize(48, 48), devicePixelRatioF()));
    ui->titleLabel->setText(title);
    ui->descriptionLabel->setText(description);

    // Style sheet of the application uses these names
    setObjectName("launchCard");
    ui->titleLabel->setObjectName("launchCardTitle");
    ui->descriptionLabel->setObjectName("launchCardText");

    // Whole card is a button, labels must not consume the mouse events
    for (QLabel* label : { ui->iconLabel, ui->titleLabel, ui->descriptionLabel })
    {
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    setAccessibleName(title);
    setAccessibleDescription(description);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(sizeHint());
}

LaunchApplicationWidget::~LaunchApplicationWidget()
{
    delete ui;
}

QSize LaunchApplicationWidget::sizeHint() const
{
    return QSize(340, 104);
}

QSize LaunchApplicationWidget::minimumSizeHint() const
{
    return sizeHint();
}
