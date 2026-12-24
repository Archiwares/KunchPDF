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

#ifndef PDFMODERNTHEME_H
#define PDFMODERNTHEME_H

#include "pdfwidgetsglobal.h"

#include <QIcon>
#include <QColor>

class QWidget;

namespace pdf
{

/// Look of the application: colors, font, style sheet and icons. All parts
/// of the user interface take their colors from here, so the light and the dark
/// variant stay consistent.
class PDF4QTLIBWIDGETSSHARED_EXPORT PDFModernTheme
{
public:
    PDFModernTheme() = delete;

    enum class Color
    {
        Window,         ///< Window, menu bar, toolbars, sidebar
        Base,           ///< Text fields and lists
        Canvas,         ///< Area behind the pages of the document
        Text,           ///< Main text
        Text2,          ///< Secondary text
        Disabled,       ///< Disabled text
        Border,         ///< Lines between the parts of the window
        Stroke,         ///< Borders of the controls
        Button,         ///< Buttons
        Menu,           ///< Popup menus and tooltips
        MenuHover,      ///< Highlighted item of the menu
        Scroll,         ///< Handle of the scrollbar
        Accent,         ///< Accent color of the system
        AccentText,     ///< Text on the accent color
        AccentHover,    ///< Accent color under the mouse cursor
        Selected,       ///< Checked button
        Hover,          ///< Button under the mouse cursor
        Pressed         ///< Pressed button
    };

    /// Applies the look to the application. Must be called after the color
    /// scheme (dark/light) is set and before the first window is created.
    static void apply();

    /// Returns color of the current theme
    static QColor getColor(Color color);

    /// Returns icon, which is drawn in the color of the current theme. Only
    /// monochromatic dark icons are changed, colored icons are returned as they are.
    /// Function can be called repeatedly on the same icon.
    static QIcon getThemedIcon(const QIcon& icon);

    /// Sets themed icons to all buttons, actions and list items of the widget
    /// and its children.
    static void updateIcons(QWidget* widget);
};

}   // namespace pdf

#endif // PDFMODERNTHEME_H
