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

#include "pdfmoderntheme.h"
#include "pdfwidgetutils.h"

#include <QFile>
#include <QHash>
#include <QEvent>
#include <QImage>
#include <QAction>
#include <QWindow>
#include <QPainter>
#include <QPalette>
#include <QLibrary>
#include <QListWidget>
#include <QStyleHints>
#include <QIconEngine>
#include <QApplication>
#include <QFontDatabase>
#include <QAbstractButton>

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#include <QAccessibilityHints>
#endif

#include <array>
#include <cmath>
#include <algorithm>

#include "pdfdbgheap.h"

namespace pdf
{

struct PDFModernThemeData
{
    static constexpr size_t COLOR_COUNT = static_cast<size_t>(PDFModernTheme::Color::Pressed) + 1;

    std::array<QColor, COLOR_COUNT> colors;
    bool isDark = false;

    /// User has chosen a contrast theme in the system settings
    bool isHighContrast = false;
    bool isInitialized = false;

    /// Icons, which were already examined. Value is true, if the
    /// icon is already themed, false, if the icon has its own colors.
    QHash<qint64, bool> knownIcons;

    QColor& operator[](PDFModernTheme::Color color) { return colors[static_cast<size_t>(color)]; }
};

/// Functions, which are used only in this file
class PDFModernThemeHelper
{
public:
    PDFModernThemeHelper() = delete;

    static PDFModernThemeData& getThemeData();
    static void initializeThemeData();
    static QPalette createPalette();
    static QString createStyleSheet();

    /// Returns true, if the icon is a dark glyph on a transparent background
    static bool isMonochromaticIcon(const QIcon& icon);

    /// Sets color of the title bar to the color of the window. Does nothing on
    /// the systems, which do not support it.
    static void updateTitleBar(QWidget* widget);

private:
    static bool isHighContrast();
    static QColor mixColors(const QColor& first, const QColor& second, qreal ratio);
    static qreal getLuminance(const QColor& color);

    /// Contrast ratio as defined by WCAG
    static qreal getContrast(const QColor& first, const QColor& second);
};

PDFModernThemeData& PDFModernThemeHelper::getThemeData()
{
    static PDFModernThemeData data;
    return data;
}

bool PDFModernThemeHelper::isHighContrast()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    return QGuiApplication::styleHints()->accessibility()->contrastPreference() == Qt::ContrastPreference::HighContrast;
#else
    return false;
#endif
}

QColor PDFModernThemeHelper::mixColors(const QColor& first, const QColor& second, qreal ratio)
{
    auto mix = [ratio](int a, int b) { return qRound(a + (b - a) * ratio); };
    return QColor(mix(first.red(), second.red()), mix(first.green(), second.green()), mix(first.blue(), second.blue()));
}

qreal PDFModernThemeHelper::getLuminance(const QColor& color)
{
    auto linearize = [](qreal value) { return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
    return 0.2126 * linearize(color.redF()) + 0.7152 * linearize(color.greenF()) + 0.0722 * linearize(color.blueF());
}

qreal PDFModernThemeHelper::getContrast(const QColor& first, const QColor& second)
{
    const qreal firstLuminance = getLuminance(first);
    const qreal secondLuminance = getLuminance(second);
    return (qMax(firstLuminance, secondLuminance) + 0.05) / (qMin(firstLuminance, secondLuminance) + 0.05);
}

void PDFModernThemeHelper::initializeThemeData()
{
    using Color = PDFModernTheme::Color;

    PDFModernThemeData& data = getThemeData();
    data.isDark = PDFWidgetUtils::isDarkTheme();
    data.isHighContrast = isHighContrast();
    data.isInitialized = true;

    if (data.isDark)
    {
        data[Color::Window] = QColor(0x20, 0x20, 0x20);
        data[Color::Base] = QColor(0x2B, 0x2B, 0x2B);
        data[Color::Canvas] = QColor(0x18, 0x18, 0x18);
        data[Color::Text] = QColor(0xFF, 0xFF, 0xFF);
        data[Color::Text2] = QColor(0xC5, 0xC5, 0xC5);
        data[Color::Disabled] = QColor(0x78, 0x78, 0x78);
        data[Color::Border] = QColor(0x35, 0x35, 0x35);
        data[Color::Stroke] = QColor(0x45, 0x45, 0x45);
        data[Color::Button] = QColor(0x37, 0x37, 0x37);
        data[Color::Menu] = QColor(0x2C, 0x2C, 0x2C);
        data[Color::Scroll] = QColor(0x8A, 0x8A, 0x8A);
    }
    else
    {
        data[Color::Window] = QColor(0xF7, 0xF7, 0xF7);
        data[Color::Base] = QColor(0xFF, 0xFF, 0xFF);
        data[Color::Canvas] = QColor(0xE6, 0xE6, 0xE6);
        data[Color::Text] = QColor(0x1B, 0x1B, 0x1B);
        data[Color::Text2] = QColor(0x5D, 0x5D, 0x5D);
        data[Color::Disabled] = QColor(0xA0, 0xA0, 0xA0);
        data[Color::Border] = QColor(0xE0, 0xE0, 0xE0);
        data[Color::Stroke] = QColor(0xC9, 0xC9, 0xC9);
        data[Color::Button] = QColor(0xFD, 0xFD, 0xFD);
        data[Color::Menu] = QColor(0xFF, 0xFF, 0xFF);
        data[Color::Scroll] = QColor(0x86, 0x86, 0x86);
    }

    if (data.isHighContrast)
    {
        // Colors of the contrast theme are chosen by the user
        const QPalette palette = QApplication::palette();
        data[Color::Window] = palette.color(QPalette::Window);
        data[Color::Canvas] = palette.color(QPalette::Window);
        data[Color::Menu] = palette.color(QPalette::Window);
        data[Color::Base] = palette.color(QPalette::Base);
        data[Color::Button] = palette.color(QPalette::Button);
        data[Color::Text] = palette.color(QPalette::WindowText);
        data[Color::Text2] = palette.color(QPalette::WindowText);
        data.isDark = getLuminance(data[Color::Window]) < 0.18;
    }

    const QColor window = data[Color::Window];
    const QColor text = data[Color::Text];

    // Accent color is chosen by the user in the system settings. We must
    // ensure, that it can be read on the background of the window.
    QColor accent = QApplication::palette().color(QPalette::Active, QPalette::Accent);
    accent.setAlpha(255);

    const QColor target = data.isDark ? QColor(Qt::white) : QColor(Qt::black);
    const qreal minimalContrast = data.isDark ? 5.0 : 4.5;
    for (int i = 0; i < 20 && getContrast(accent, window) < minimalContrast; ++i)
    {
        accent = mixColors(accent, target, 0.08);
    }

    const bool isBlackBetter = getContrast(accent, Qt::black) > getContrast(accent, Qt::white);
    data[Color::Accent] = accent;
    data[Color::AccentText] = isBlackBetter ? QColor(Qt::black) : QColor(Qt::white);
    data[Color::AccentHover] = mixColors(accent, window, 0.12);
    data[Color::Selected] = mixColors(window, accent, data.isDark ? 0.26 : 0.16);
    data[Color::Hover] = mixColors(window, text, data.isDark ? 0.09 : 0.06);
    data[Color::Pressed] = mixColors(window, text, data.isDark ? 0.05 : 0.10);
    data[Color::MenuHover] = mixColors(data[Color::Menu], text, data.isDark ? 0.09 : 0.06);
}

QPalette PDFModernThemeHelper::createPalette()
{
    using Color = PDFModernTheme::Color;

    PDFModernThemeData& data = getThemeData();
    const QColor base = data[Color::Base];
    const QColor text = data[Color::Text];
    const QColor window = data[Color::Window];
    const QColor button = data[Color::Button];

    QPalette palette = QApplication::palette();
    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, mixColors(base, text, 0.03));
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, button);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, text);
    palette.setColor(QPalette::ToolTipBase, data[Color::Menu]);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Highlight, data[Color::Accent]);
    palette.setColor(QPalette::HighlightedText, data[Color::AccentText]);
    palette.setColor(QPalette::Accent, data[Color::Accent]);
    palette.setColor(QPalette::Link, data[Color::Accent]);
    palette.setColor(QPalette::LinkVisited, data[Color::Accent]);

    // Shades for frames and lines
    palette.setColor(QPalette::Light, data.isDark ? QColor(0x4A, 0x4A, 0x4A) : QColor(0xFF, 0xFF, 0xFF));
    palette.setColor(QPalette::Midlight, data.isDark ? QColor(0x3C, 0x3C, 0x3C) : QColor(0xEF, 0xEF, 0xEF));
    palette.setColor(QPalette::Mid, data[Color::Stroke]);
    palette.setColor(QPalette::Dark, data.isDark ? QColor(0x5A, 0x5A, 0x5A) : QColor(0xA8, 0xA8, 0xA8));
    palette.setColor(QPalette::Shadow, data.isDark ? QColor(0x10, 0x10, 0x10) : QColor(0x80, 0x80, 0x80));

    QColor placeholderText = text;
    placeholderText.setAlpha(140);
    palette.setColor(QPalette::PlaceholderText, placeholderText);

    const QColor disabled = data[Color::Disabled];
    palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    palette.setColor(QPalette::Disabled, QPalette::Text, disabled);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    palette.setColor(QPalette::Disabled, QPalette::Highlight, data[Color::Stroke]);
    palette.setColor(QPalette::Disabled, QPalette::HighlightedText, disabled);

    return palette;
}

QString PDFModernThemeHelper::createStyleSheet()
{
    using Color = PDFModernTheme::Color;

    QFile file(QStringLiteral(":/moderntheme/kunch.qss"));
    if (!file.open(QFile::ReadOnly | QFile::Text))
    {
        return QString();
    }

    QString styleSheet = QString::fromUtf8(file.readAll());

    constexpr std::array<std::pair<const char*, Color>, PDFModernThemeData::COLOR_COUNT> names = {
        std::pair<const char*, Color>{ "@window@", Color::Window },
        { "@base@", Color::Base },
        { "@canvas@", Color::Canvas },
        { "@text@", Color::Text },
        { "@text2@", Color::Text2 },
        { "@disabled@", Color::Disabled },
        { "@border@", Color::Border },
        { "@stroke@", Color::Stroke },
        { "@button@", Color::Button },
        { "@menu@", Color::Menu },
        { "@menuHover@", Color::MenuHover },
        { "@scroll@", Color::Scroll },
        { "@accent@", Color::Accent },
        { "@accentText@", Color::AccentText },
        { "@accentHover@", Color::AccentHover },
        { "@selected@", Color::Selected },
        { "@hover@", Color::Hover },
        { "@pressed@", Color::Pressed }
    };

    PDFModernThemeData& data = getThemeData();
    for (const auto& [name, color] : names)
    {
        styleSheet.replace(QLatin1String(name), data[color].name());
    }

    // Chevrons are named by the background, on which they are used
    styleSheet.replace(QLatin1String("@chevron@"), data.isDark ? QLatin1String(":/moderntheme/chevron-dark.svg") : QLatin1String(":/moderntheme/chevron-light.svg"));
    styleSheet.replace(QLatin1String("@accentChevron@"), data[Color::AccentText].lightness() > 127 ? QLatin1String(":/moderntheme/chevron-accent-dark.svg") : QLatin1String(":/moderntheme/chevron-accent-light.svg"));
    return styleSheet;
}

/// Icon engine, which draws other icon in a single color, sharp in
/// every size and on every screen scaling.
class PDFThemedIconEngine final : public QIconEngine
{
public:
    explicit PDFThemedIconEngine(QIcon source) :
        m_source(std::move(source))
    {

    }

    virtual void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override
    {
        const qreal scale = painter->device() ? painter->device()->devicePixelRatio() : qApp->devicePixelRatio();
        const QPixmap pixmap = scaledPixmap(rect.size(), mode, state, scale);

        if (!pixmap.isNull())
        {
            QRectF target(QPointF(0, 0), pixmap.deviceIndependentSize());
            target.moveCenter(QRectF(rect).center());
            painter->drawPixmap(target.topLeft(), pixmap);
        }
    }

    virtual QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    virtual QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
        QPixmap pixmap = m_source.pixmap(size, scale, QIcon::Normal, state);

        if (!pixmap.isNull())
        {
            const bool isDark = PDFModernThemeHelper::getThemeData().isDark;

            QColor color;
            if (mode == QIcon::Disabled)
            {
                color = isDark ? QColor(0x6E, 0x6E, 0x6E) : QColor(0xAB, 0xAB, 0xAB);
            }
            else
            {
                color = isDark ? QColor(0xED, 0xED, 0xED) : QColor(0x2B, 0x2B, 0x2B);
            }

            QPainter painter(&pixmap);
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(QRectF(QPointF(0, 0), pixmap.deviceIndependentSize()), color);
        }

        return pixmap;
    }

    virtual QSize actualSize(const QSize& size, QIcon::Mode, QIcon::State state) override
    {
        return m_source.actualSize(size, QIcon::Normal, state);
    }

    virtual QList<QSize> availableSizes(QIcon::Mode, QIcon::State state) override
    {
        return m_source.availableSizes(QIcon::Normal, state);
    }

    virtual QString key() const override { return QStringLiteral("PDFThemedIconEngine"); }
    virtual QIconEngine* clone() const override { return new PDFThemedIconEngine(*this); }
    virtual bool isNull() override { return m_source.isNull(); }

private:
    QIcon m_source;
};

bool PDFModernThemeHelper::isMonochromaticIcon(const QIcon& icon)
{
    const QImage image = icon.pixmap(QSize(32, 32), 1.0).toImage().convertToFormat(QImage::Format_ARGB32);

    int transparentCount = 0;
    int opaqueCount = 0;

    for (int y = 0; y < image.height(); ++y)
    {
        const QRgb* line = reinterpret_cast<const QRgb*>(image.constScanLine(y));

        for (int x = 0; x < image.width(); ++x)
        {
            const QRgb pixel = line[x];

            if (qAlpha(pixel) < 128)
            {
                ++transparentCount;
                continue;
            }

            ++opaqueCount;
            const int maximum = std::max({ qRed(pixel), qGreen(pixel), qBlue(pixel) });
            const int minimum = std::min({ qRed(pixel), qGreen(pixel), qBlue(pixel) });

            if (maximum > 90 || maximum - minimum > 16)
            {
                return false;
            }
        }
    }

    // Samples of the colors are filled rectangles. They must keep
    // their color, even if the color is black.
    return opaqueCount > 0 && transparentCount * 5 >= image.width() * image.height();
}

void PDFModernThemeHelper::updateTitleBar(QWidget* widget)
{
#ifdef Q_OS_WIN
    if (!widget->windowHandle() || getThemeData().isHighContrast)
    {
        return;
    }

    using DwmSetWindowAttributeFunction = long(__stdcall*)(void*, unsigned long, const void*, unsigned long);
    static const DwmSetWindowAttributeFunction setWindowAttribute = reinterpret_cast<DwmSetWindowAttributeFunction>(QLibrary::resolve(QStringLiteral("dwmapi"), "DwmSetWindowAttribute"));

    if (!setWindowAttribute)
    {
        return;
    }

    auto setColor = [widget](unsigned long attribute, QColor color)
    {
        const unsigned long value = static_cast<unsigned long>(color.red()) | (static_cast<unsigned long>(color.green()) << 8) | (static_cast<unsigned long>(color.blue()) << 16);
        setWindowAttribute(reinterpret_cast<void*>(widget->winId()), attribute, &value, sizeof(value));
    };

    constexpr unsigned long ATTRIBUTE_CAPTION_COLOR = 35;
    constexpr unsigned long ATTRIBUTE_TEXT_COLOR = 36;
    setColor(ATTRIBUTE_CAPTION_COLOR, PDFModernTheme::getColor(PDFModernTheme::Color::Window));
    setColor(ATTRIBUTE_TEXT_COLOR, PDFModernTheme::getColor(PDFModernTheme::Color::Text));
#else
    Q_UNUSED(widget);
#endif
}

/// Finishes the look of each window, when the window is being shown
class PDFModernThemeEventFilter final : public QObject
{
public:
    using QObject::QObject;

    virtual bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() == QEvent::Show && watched->isWidgetType())
        {
            QWidget* widget = static_cast<QWidget*>(watched);

            if (widget->isWindow())
            {
                PDFModernTheme::updateIcons(widget);

                const Qt::WindowType type = widget->windowType();
                if (type == Qt::Window || type == Qt::Dialog || type == Qt::Tool)
                {
                    PDFModernThemeHelper::updateTitleBar(widget);
                }
            }
        }

        return QObject::eventFilter(watched, event);
    }
};

void PDFModernTheme::apply()
{
    PDFModernThemeHelper::initializeThemeData();

    // Contrast themes of the system are left as they are
    if (!PDFModernThemeHelper::getThemeData().isHighContrast)
    {
        QApplication::setPalette(PDFModernThemeHelper::createPalette());

        // Font of the Windows 11, which is designed to be readable in small sizes
        const QString fontFamily = QStringLiteral("Segoe UI Variable Text");
        if (QFontDatabase::hasFamily(fontFamily))
        {
            QFont font = QApplication::font();
            font.setFamilies({ fontFamily, QStringLiteral("Segoe UI") });
            QApplication::setFont(font);
        }

        qApp->setStyleSheet(PDFModernThemeHelper::createStyleSheet());
    }

    static bool isEventFilterInstalled = false;
    if (!isEventFilterInstalled)
    {
        qApp->installEventFilter(new PDFModernThemeEventFilter(qApp));
        isEventFilterInstalled = true;
    }
}

QColor PDFModernTheme::getColor(Color color)
{
    PDFModernThemeData& data = PDFModernThemeHelper::getThemeData();

    if (!data.isInitialized)
    {
        PDFModernThemeHelper::initializeThemeData();
    }

    return data[color];
}

QIcon PDFModernTheme::getThemedIcon(const QIcon& icon)
{
    if (icon.isNull())
    {
        return icon;
    }

    QHash<qint64, bool>& knownIcons = PDFModernThemeHelper::getThemeData().knownIcons;
    if (knownIcons.contains(icon.cacheKey()))
    {
        return icon;
    }

    if (!PDFModernThemeHelper::isMonochromaticIcon(icon))
    {
        knownIcons[icon.cacheKey()] = false;
        return icon;
    }

    QIcon themedIcon(new PDFThemedIconEngine(icon));
    knownIcons[themedIcon.cacheKey()] = true;
    return themedIcon;
}

QIcon PDFModernTheme::createColorIcon(const QColor& color, QSize size, const QWidget* widget)
{
    const qreal devicePixelRatio = widget ? widget->devicePixelRatioF() : qApp->devicePixelRatio();

    QPixmap pixmap((QSizeF(size) * devicePixelRatio).toSize());
    pixmap.setDevicePixelRatio(devicePixelRatio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(getColorSampleOutline(), 1.0));
    painter.setBrush(color.isValid() ? QBrush(color) : QBrush(Qt::black));
    painter.drawRoundedRect(QRectF(QPointF(0.0, 0.0), QSizeF(size)).adjusted(0.5, 0.5, -0.5, -0.5), 2.0, 2.0);
    painter.end();

    // The sample must keep its color
    QIcon icon(pixmap);
    PDFModernThemeHelper::getThemeData().knownIcons[icon.cacheKey()] = false;
    return icon;
}

QColor PDFModernTheme::getColorSampleOutline()
{
    QColor color = getColor(Color::Text);
    color.setAlpha(120);
    return color;
}

void PDFModernTheme::updateIcons(QWidget* widget)
{
    auto updateIcon = [](auto* object)
    {
        const QIcon icon = object->icon();
        const QIcon themedIcon = getThemedIcon(icon);

        if (themedIcon.cacheKey() != icon.cacheKey())
        {
            object->setIcon(themedIcon);
        }
    };

    auto updateWidget = [&updateIcon](QWidget* currentWidget)
    {
        const QList<QAction*> actions = currentWidget->actions();
        for (QAction* action : actions)
        {
            updateIcon(action);
        }

        if (QAbstractButton* button = qobject_cast<QAbstractButton*>(currentWidget))
        {
            updateIcon(button);
        }

        if (QListWidget* listWidget = qobject_cast<QListWidget*>(currentWidget))
        {
            for (int i = 0; i < listWidget->count(); ++i)
            {
                updateIcon(listWidget->item(i));
            }
        }
    };

    updateWidget(widget);

    const QList<QWidget*> children = widget->findChildren<QWidget*>();
    for (QWidget* child : children)
    {
        updateWidget(child);
    }
}

}   // namespace pdf
