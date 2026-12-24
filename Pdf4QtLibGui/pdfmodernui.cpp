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

#include "pdfmodernui.h"
#include "pdfrecentfilemanager.h"
#include "pdfmoderntheme.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPushButton>
#include <QStyle>
#include <QToolBar>
#include <QVBoxLayout>

#include "pdfdbgheap.h"

namespace pdfviewer
{

PDFMainToolBarBuilder::PDFMainToolBarBuilder(QToolBar* toolBar) :
    BaseClass(toolBar),
    m_toolBar(toolBar)
{
    m_toolBar->clear();
    m_toolBar->setMovable(false);
    m_toolBar->installEventFilter(this);
}

void PDFMainToolBarBuilder::addActions(std::initializer_list<QAction*> actions)
{
    for (QAction* action : actions)
    {
        if (action)
        {
            m_toolBar->addAction(action);
        }
        else
        {
            m_toolBar->addSeparator();
        }
    }
}

QToolButton* PDFMainToolBarBuilder::addActionGroup(const QList<QAction*>& actions, const QString& label)
{
    QToolButton* button = new QToolButton(m_toolBar);
    QMenu* menu = new QMenu(button);

    for (QAction* action : actions)
    {
        if (!action)
        {
            menu->addSeparator();
            continue;
        }

        menu->addAction(action);

        // The tool can be also selected from the main menu or by a shortcut
        connect(action, &QAction::triggered, button, [button, action]() { button->setDefaultAction(action); });
    }

    button->setPopupMode(QToolButton::MenuButtonPopup);
    button->setMenu(menu);
    button->setDefaultAction(actions.front());

    if (!label.isEmpty())
    {
        button->setAccessibleName(label);
    }

    m_toolBar->addWidget(button);
    return button;
}

QToolButton* PDFMainToolBarBuilder::addLabeledAction(QAction* action, const QString& label, QMenu* menu)
{
    // The button takes its label from the icon text of the action
    action->setIconText(label);

    QToolButton* button = new QToolButton(m_toolBar);
    button->setDefaultAction(action);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    if (menu)
    {
        button->setPopupMode(QToolButton::MenuButtonPopup);
        button->setMenu(menu);
    }

    m_toolBar->addWidget(button);
    m_labeledButtons << button;
    return button;
}

QToolButton* PDFMainToolBarBuilder::addLabeledMenu(QMenu* menu, const QIcon& icon, const QString& label, const QString& toolTip)
{
    QToolButton* button = new QToolButton(m_toolBar);
    button->setText(label);
    button->setIcon(icon);
    button->setToolTip(toolTip);
    button->setPopupMode(QToolButton::InstantPopup);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setMenu(menu);

    auto updateActiveState = [button, menu]()
    {
        const QList<QAction*> actions = menu->actions();
        const bool isActive = std::any_of(actions.cbegin(), actions.cend(), [](const QAction* action) { return action->isCheckable() && action->isChecked(); });

        if (button->property("toolActive").toBool() != isActive)
        {
            button->setProperty("toolActive", isActive);
            button->style()->unpolish(button);
            button->style()->polish(button);
            button->update();
        }
    };

    for (QAction* action : menu->actions())
    {
        connect(action, &QAction::toggled, button, updateActiveState);
    }
    updateActiveState();

    m_toolBar->addWidget(button);
    m_labeledButtons << button;
    return button;
}

bool PDFMainToolBarBuilder::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_toolBar && (event->type() == QEvent::Resize || event->type() == QEvent::Show))
    {
        // Layout must not be changed, while it is being computed
        QMetaObject::invokeMethod(this, &PDFMainToolBarBuilder::updateLabels, Qt::QueuedConnection);
    }

    return BaseClass::eventFilter(watched, event);
}

void PDFMainToolBarBuilder::updateLabels()
{
    if (m_labeledButtons.isEmpty() || !m_toolBar->isVisible())
    {
        return;
    }

    if (m_labelsVisible)
    {
        m_widthWithLabels = m_toolBar->sizeHint().width();

        if (m_toolBar->width() < m_widthWithLabels)
        {
            setLabelsVisible(false);
        }
    }
    else if (m_toolBar->width() >= m_widthWithLabels)
    {
        setLabelsVisible(true);
    }
}

void PDFMainToolBarBuilder::setLabelsVisible(bool visible)
{
    m_labelsVisible = visible;

    for (QToolButton* button : m_labeledButtons)
    {
        button->setToolButtonStyle(visible ? Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly);
    }
}

void setMenuBarSearchBox(QMenuBar* menuBar, QLineEdit* searchBox)
{
    // Corner widget is aligned to the top right corner of the window,
    // margins are needed to align the search box with the menu.
    QWidget* cornerWidget = new QWidget(menuBar);
    QHBoxLayout* layout = new QHBoxLayout(cornerWidget);
    layout->setContentsMargins(0, 0, 10, 0);
    layout->addWidget(searchBox);

    searchBox->setPlaceholderText(PDFWelcomeWidget::tr("Search commands"));
    searchBox->addAction(pdf::PDFModernTheme::getThemedIcon(QIcon(":/resources/find.svg")), QLineEdit::LeadingPosition);

    menuBar->setCornerWidget(cornerWidget);
}

PDFWelcomeFileButton::PDFWelcomeFileButton(QWidget* parent) :
    BaseClass(parent)
{
    setIcon(pdf::PDFModernTheme::getThemedIcon(QIcon(":/resources/document-pdf.svg")));
    setIconSize(QSize(24, 24));
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void PDFWelcomeFileButton::setFileName(const QString& fileName)
{
    m_fileName = fileName;

    const QFileInfo fileInfo(fileName);
    setText(fileInfo.fileName());
    setToolTip(QDir::toNativeSeparators(fileName));
    update();
}

QSize PDFWelcomeFileButton::sizeHint() const
{
    return QSize(320, 2 * fontMetrics().height() + 20);
}

QSize PDFWelcomeFileButton::minimumSizeHint() const
{
    return QSize(120, sizeHint().height());
}

void PDFWelcomeFileButton::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    using Theme = pdf::PDFModernTheme;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (isDown() || underMouse())
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::getColor(isDown() ? Theme::Color::Pressed : Theme::Color::Hover));
        painter.drawRoundedRect(rect(), 6, 6);
    }

    if (hasFocus())
    {
        painter.setPen(QPen(Theme::getColor(Theme::Color::Accent), 1.5));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0), 6, 6);
    }

    constexpr int margin = 12;
    const QRect iconRect(QPoint(margin, (height() - iconSize().height()) / 2), iconSize());
    icon().paint(&painter, iconRect);

    const int textLeft = iconRect.right() + 1 + margin;
    const int lineHeight = fontMetrics().height();
    const QRect textRect(textLeft, (height() - 2 * lineHeight) / 2, width() - textLeft - margin, 2 * lineHeight);
    const QString folder = QDir::toNativeSeparators(QFileInfo(m_fileName).path());

    painter.setPen(Theme::getColor(Theme::Color::Text));
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextSingleLine, fontMetrics().elidedText(text(), Qt::ElideMiddle, textRect.width()));
    painter.setPen(Theme::getColor(Theme::Color::Text2));
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignBottom | Qt::TextSingleLine, fontMetrics().elidedText(folder, Qt::ElideMiddle, textRect.width()));
}

PDFWelcomeWidget::PDFWelcomeWidget(const QString& description,
                                   QAction* openAction,
                                   PDFRecentFileManager* recentFileManager,
                                   QWidget* parent) :
    BaseClass(parent),
    m_recentFileManager(recentFileManager)
{
    setObjectName("welcomePage");

    QWidget* content = new QWidget(this);
    content->setMaximumWidth(520);

    QVBoxLayout* pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(24, 24, 24, 24);
    pageLayout->addStretch(2);
    QHBoxLayout* rowLayout = new QHBoxLayout();
    rowLayout->addStretch(1);
    rowLayout->addWidget(content, 100);
    rowLayout->addStretch(1);
    pageLayout->addLayout(rowLayout);
    pageLayout->addStretch(3);

    m_header = new QWidget(content);
    QVBoxLayout* headerLayout = new QVBoxLayout(m_header);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(0);

    QLabel* iconLabel = new QLabel(m_header);
    iconLabel->setPixmap(QApplication::windowIcon().pixmap(QSize(72, 72), devicePixelRatioF()));
    headerLayout->addWidget(iconLabel, 0, Qt::AlignHCenter);
    headerLayout->addSpacing(14);

    QLabel* titleLabel = new QLabel(QApplication::applicationDisplayName(), m_header);
    titleLabel->setObjectName("welcomeTitle");
    headerLayout->addWidget(titleLabel, 0, Qt::AlignHCenter);
    headerLayout->addSpacing(4);

    QLabel* descriptionLabel = new QLabel(description, m_header);
    descriptionLabel->setObjectName("welcomeText");
    headerLayout->addWidget(descriptionLabel, 0, Qt::AlignHCenter);
    headerLayout->addSpacing(22);

    QPushButton* openButton = new QPushButton(tr("Open file"), m_header);
    openButton->setObjectName("welcomeOpenButton");
    openButton->setCursor(Qt::PointingHandCursor);
    connect(openButton, &QPushButton::clicked, openAction, &QAction::trigger);
    headerLayout->addWidget(openButton, 0, Qt::AlignHCenter);
    headerLayout->addSpacing(10);

    QLabel* dropLabel = new QLabel(tr("or drop a file anywhere in this window"), m_header);
    dropLabel->setObjectName("welcomeText");
    headerLayout->addWidget(dropLabel, 0, Qt::AlignHCenter);

    QVBoxLayout* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    contentLayout->addWidget(m_header);

    m_recentFilesLabel = new QLabel(tr("Recent files"), content);
    m_recentFilesLabel->setObjectName("welcomeHeading");
    contentLayout->addWidget(m_recentFilesLabel);

    for (int i = 0; i < MAXIMUM_FILES; ++i)
    {
        PDFWelcomeFileButton* button = new PDFWelcomeFileButton(content);
        connect(button, &QToolButton::clicked, this, [this, button]() { Q_EMIT m_recentFileManager->fileOpenRequest(button->getFileName()); });
        contentLayout->addWidget(button);
        m_fileButtons << button;
    }

    connect(m_recentFileManager, &PDFRecentFileManager::recentFilesChanged, this, &PDFWelcomeWidget::updateRecentFiles);

    parent->installEventFilter(this);
    setGeometry(parent->rect());
    raise();
}

bool PDFWelcomeWidget::eventFilter(QObject* watched, QEvent* event)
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

void PDFWelcomeWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), pdf::PDFModernTheme::getColor(pdf::PDFModernTheme::Color::Canvas));
}

void PDFWelcomeWidget::resizeEvent(QResizeEvent* event)
{
    BaseClass::resizeEvent(event);
    updateRecentFiles();
}

void PDFWelcomeWidget::showEvent(QShowEvent* event)
{
    BaseClass::showEvent(event);
    updateRecentFiles();
}

void PDFWelcomeWidget::updateRecentFiles()
{
    const QStringList& recentFiles = m_recentFileManager->getRecentFiles();

    const QMargins margins = layout()->contentsMargins();
    const int availableHeight = height() - margins.top() - margins.bottom() - m_header->sizeHint().height() - m_recentFilesLabel->sizeHint().height();
    const int fittingFiles = qMax(0, availableHeight / qMax(1, m_fileButtons.front()->sizeHint().height()));
    const int count = qMin(fittingFiles, int(qMin(recentFiles.size(), m_fileButtons.size())));

    for (int i = 0; i < m_fileButtons.size(); ++i)
    {
        if (i < count)
        {
            m_fileButtons[i]->setFileName(recentFiles[i]);
        }
        m_fileButtons[i]->setVisible(i < count);
    }
    m_recentFilesLabel->setVisible(count > 0);
}

}   // namespace pdfviewer
