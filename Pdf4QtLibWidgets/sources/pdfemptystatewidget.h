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

#ifndef PDFEMPTYSTATEWIDGET_H
#define PDFEMPTYSTATEWIDGET_H

#include "pdfwidgetsglobal.h"

#include <QWidget>

class QAction;
class QLabel;
class QHBoxLayout;
class QPushButton;

namespace pdf
{

/// Page shown over an empty document area. It explains what the area is
/// for and offers the first steps as buttons. The widget covers its whole
/// parent and follows its size.
class PDF4QTLIBWIDGETSSHARED_EXPORT PDFEmptyStateWidget : public QWidget
{
    Q_OBJECT

private:
    using BaseClass = QWidget;

public:
    /// Creates new page, which covers the parent
    /// \param title Title
    /// \param description Short description under the title
    /// \param parent Widget to be covered
    explicit PDFEmptyStateWidget(const QString& title, const QString& description, QWidget* parent);

    enum class ButtonType
    {
        Primary,    ///< Main action, drawn in the accent color under the secondary buttons
        Secondary   ///< Other actions, side by side
    };

    /// Adds a button, which triggers the action
    /// \param text Text of the button
    /// \param action Triggered action
    /// \param type Type of the button
    /// \returns Created button, which is owned by this widget
    QPushButton* addButton(const QString& text, QAction* action, ButtonType type);

    /// Sets the text of the last line of the page (hint)
    /// \param hint Text of the hint, or an empty string
    void setHint(const QString& hint);

    virtual bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    virtual void paintEvent(QPaintEvent* event) override;
    virtual void showEvent(QShowEvent* event) override;

private:
    QHBoxLayout* m_secondaryLayout = nullptr;
    QHBoxLayout* m_primaryLayout = nullptr;
    QLabel* m_hintLabel = nullptr;
};

}   // namespace pdf

#endif // PDFEMPTYSTATEWIDGET_H
