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

#ifndef PDFMODERNUI_H
#define PDFMODERNUI_H

#include "pdfviewerglobal.h"

#include <QIcon>
#include <QList>
#include <QObject>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QWidget>

class QAction;
class QLabel;
class QLineEdit;
class QMenu;
class QMenuBar;
class QPushButton;
class QToolBar;

namespace pdfviewer
{

class PDFRecentFileManager;

/// Builder of the main toolbar. The toolbar has a single row, tools, which belong
/// together, share a single button with a menu. Buttons with labels lose
/// the labels, when the window is too narrow for them.
class PDF4QTLIBGUILIBSHARED_EXPORT PDFMainToolBarBuilder : public QObject
{
    Q_OBJECT

private:
    using BaseClass = QObject;

public:
    /// Creates the builder and clears the toolbar.
    /// \param toolBar Main toolbar (it is also the parent of this object)
    explicit PDFMainToolBarBuilder(QToolBar* toolBar);

    /// Adds actions as ordinary buttons. Null action adds a separator.
    void addActions(std::initializer_list<QAction*> actions);

    /// Adds a button with a menu. Click on the button triggers the action, which was used
    /// last, other actions are in the menu. Null action adds a separator to the menu.
    QToolButton* addActionGroup(const QList<QAction*>& actions, const QString& label = QString());

    /// Adds a button with a label, which triggers the action. If menu is given,
    /// then the button also has an arrow, which opens the menu.
    QToolButton* addLabeledAction(QAction* action, const QString& label, QMenu* menu);

    /// Adds a button with a label, which opens the menu. The button is highlighted,
    /// when some action of the menu is checked.
    QToolButton* addLabeledMenu(QMenu* menu, const QIcon& icon, const QString& label, const QString& toolTip);

    /// Places the search box of the commands to the right corner of the menu bar
    static void setMenuBarSearchBox(QMenuBar* menuBar, QLineEdit* searchBox);

    virtual bool eventFilter(QObject* watched, QEvent* event) override;

private:
    /// Shows the labels, if there is a space for them, hides them otherwise
    void updateLabels();

    void setLabelsVisible(bool visible);

    QToolBar* m_toolBar = nullptr;
    QList<QToolButton*> m_labeledButtons;
    int m_widthWithLabels = 0;
    bool m_labelsVisible = true;
};

/// Recently opened file on the welcome page. Displays the file name and the folder.
class PDFWelcomeFileButton : public QToolButton
{
    Q_OBJECT

private:
    using BaseClass = QToolButton;

public:
    explicit PDFWelcomeFileButton(QWidget* parent);

    void setFileName(const QString& fileName);
    const QString& getFileName() const { return m_fileName; }

    virtual QSize sizeHint() const override;
    virtual QSize minimumSizeHint() const override;

protected:
    virtual void paintEvent(QPaintEvent* event) override;

private:
    QString m_fileName;
};

/// Welcome page. It covers the parent widget, when no document is opened.
class PDF4QTLIBGUILIBSHARED_EXPORT PDFWelcomeWidget : public QWidget
{
    Q_OBJECT

private:
    using BaseClass = QWidget;

public:
    /// \param description Sentence displayed under the name of the application
    /// \param openAction Action, which opens a document
    /// \param recentFileManager Recent file manager
    /// \param parent Widget, which is covered by the welcome page
    explicit PDFWelcomeWidget(const QString& description,
                              QAction* openAction,
                              PDFRecentFileManager* recentFileManager,
                              QWidget* parent);

    virtual bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    virtual void changeEvent(QEvent* event) override;
    virtual void paintEvent(QPaintEvent* event) override;
    virtual void resizeEvent(QResizeEvent* event) override;
    virtual void showEvent(QShowEvent* event) override;

private:
    static constexpr int MAXIMUM_FILES = 5;

    /// Updates the list of the recent files. Only as many files,
    /// as fit into the window, are displayed.
    void updateRecentFiles();

    PDFRecentFileManager* m_recentFileManager = nullptr;
    QWidget* m_content = nullptr;
    QWidget* m_header = nullptr;
    QLabel* m_recentFilesLabel = nullptr;
    QList<PDFWelcomeFileButton*> m_fileButtons;
};

/// Draws thumbnail of a page with a thin border and with the page number below it.
/// Selected page is marked by a rounded background and a border in the accent color.
class PDFThumbnailItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

private:
    using BaseClass = QStyledItemDelegate;

public:
    explicit PDFThumbnailItemDelegate(QObject* parent);

    /// Returns size of the space around the page (space for the page number included)
    static QSize getExtraSize(const QWidget* widget);

    virtual void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    static constexpr int MARGIN = 8;
    static constexpr int SPACING = 4;
};

}   // namespace pdfviewer

#endif // PDFMODERNUI_H
