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


#include "pdfupdatechecker.h"
#include "pdfconstants.h"
#include "pdfmoderntheme.h"

#include <QCoreApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkProxyFactory>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QThread>
#include <QVBoxLayout>

#include <memory>
#include <utility>

#include "pdfdbgheap.h"

namespace pdfviewer
{

/// Request for the information about the latest version. It runs in a separate thread, because
/// the detection of the proxy server of the system can block the thread for several seconds.
class PDFUpdateRequest : public QThread
{
public:
    explicit PDFUpdateRequest(const QUrl& url, QObject* parent) :
        QThread(parent),
        m_url(url),
        m_isFinished(false)
    {

    }

    /// Returns true, if the server has answered (also if nothing is published yet)
    bool isAnswered() const { return m_isFinished; }

    /// Returns answer of the server. It is empty, if nothing is published yet.
    const QByteArray& getData() const { return m_data; }

protected:
    virtual void run() override
    {
        QNetworkAccessManager manager;

        const QList<QNetworkProxy> proxies = QNetworkProxyFactory::systemProxyForQuery(QNetworkProxyQuery(m_url));
        if (!proxies.isEmpty())
        {
            manager.setProxy(proxies.front());
        }

        QNetworkRequest request(m_url);
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("KunchPDF"));
        request.setRawHeader("Accept", "application/vnd.github+json");
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
        request.setTransferTimeout(TIMEOUT_MILLISECONDS);

        std::unique_ptr<QNetworkReply> reply(manager.get(request));
        QObject::connect(reply.get(), &QNetworkReply::finished, this, &QThread::quit, Qt::DirectConnection);
        QObject::connect(reply.get(), &QNetworkReply::downloadProgress, reply.get(), [&reply](qint64 bytesReceived, qint64)
        {
            if (bytesReceived > MAXIMUM_SIZE)
            {
                reply->abort();
            }
        });

        exec();

        if (!reply->isFinished())
        {
            // Application is being closed
            reply->abort();
            return;
        }

        const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() == QNetworkReply::NoError && statusCode == 200)
        {
            m_data = reply->readAll();
            m_isFinished = !m_data.isEmpty();
        }
        else if (statusCode == 404)
        {
            // There is no published version
            m_isFinished = true;
        }
    }

private:
    static constexpr int TIMEOUT_MILLISECONDS = 10000;
    static constexpr qint64 MAXIMUM_SIZE = 1024 * 1024;

    QUrl m_url;
    QByteArray m_data;
    bool m_isFinished;
};

class PDFUpdateCheckerHelper
{
public:
    PDFUpdateCheckerHelper() = delete;

    static constexpr const char* CHECK_URL = "https://api.github.com/repos/Archiwares/KunchPDF/releases/latest";
    static constexpr const char* CHECK_URL_VARIABLE = "PDF4QT_UPDATE_CHECK_URL";
    static constexpr int CHECK_INTERVAL_SECONDS = 6 * 60 * 60;

    static constexpr const char* KEY_CHECK_TIME = "UpdateCheck/checkTime";
    static constexpr const char* KEY_VERSION = "UpdateCheck/version";
    static constexpr const char* KEY_INSTALLER_URL = "UpdateCheck/installerUrl";
    static constexpr const char* KEY_PAGE_URL = "UpdateCheck/pageUrl";
    static constexpr const char* KEY_POSTPONED_VERSION = "UpdateCheck/postponedVersion";
    static constexpr const char* KEY_POSTPONED_UNTIL = "UpdateCheck/postponedUntil";

    static QSettings getSettings()
    {
        return QSettings(QSettings::IniFormat, QSettings::UserScope, QCoreApplication::organizationName(), QCoreApplication::applicationName());
    }
};

bool PDFUpdateInfo::hasInstaller() const
{
#ifdef Q_OS_WIN
    return installerUrl.isValid();
#else
    return false;
#endif
}

QString PDFUpdateInfo::getVersionText() const
{
    QList<int> segments = version.segments();

    while (segments.size() < 3)
    {
        segments << 0;
    }

    while (segments.size() > 3 && segments.back() == 0)
    {
        segments.pop_back();
    }

    return QVersionNumber(segments).toString();
}

PDFUpdateChecker::PDFUpdateChecker(QObject* parent) :
    BaseClass(parent),
    m_request(nullptr),
    m_currentVersion(parseVersion(QString::fromLatin1(pdf::PDF_LIBRARY_VERSION))),
    m_checkUrl(QString::fromLatin1(PDFUpdateCheckerHelper::CHECK_URL)),
    m_isManual(false)
{
    // Address for testing. Addresses in the answer must lead to the
    // published versions of the project regardless of this address.
    const QString checkUrl = qEnvironmentVariable(PDFUpdateCheckerHelper::CHECK_URL_VARIABLE);
    if (!checkUrl.isEmpty())
    {
        m_checkUrl = QUrl(checkUrl);
    }
}

PDFUpdateChecker::~PDFUpdateChecker()
{
    if (m_request)
    {
        m_request->disconnect(this);
        m_request->quit();
        m_request->wait();
        delete m_request;
        m_request = nullptr;
    }
}

void PDFUpdateChecker::checkAutomatically()
{
    if (isActive())
    {
        return;
    }

    QDateTime checkTime;
    const PDFUpdateInfo info = loadLastResult(&checkTime);
    const qint64 elapsedSeconds = checkTime.isValid() ? checkTime.secsTo(QDateTime::currentDateTimeUtc()) : -1;

    if (elapsedSeconds >= 0 && elapsedSeconds < PDFUpdateCheckerHelper::CHECK_INTERVAL_SECONDS)
    {
        announceAutomatically(info);
        return;
    }

    m_isManual = false;
    startRequest();
}

void PDFUpdateChecker::checkNow()
{
    m_isManual = true;

    if (!isActive())
    {
        startRequest();
    }
}

void PDFUpdateChecker::postpone(const PDFUpdateInfo& info, int days)
{
    QSettings settings = PDFUpdateCheckerHelper::getSettings();
    settings.setValue(PDFUpdateCheckerHelper::KEY_POSTPONED_VERSION, info.version.toString());
    settings.setValue(PDFUpdateCheckerHelper::KEY_POSTPONED_UNTIL, QDateTime::currentDateTimeUtc().addDays(qBound(0, days, MAXIMUM_POSTPONE_DAYS)));
}

QVersionNumber PDFUpdateChecker::parseVersion(const QString& tag)
{
    static const QRegularExpression expression(QStringLiteral("^[^0-9]*([0-9]{1,5}(?:\\.[0-9]{1,5}){1,3})(?![0-9.])"));

    const QRegularExpressionMatch match = expression.match(tag);
    return match.hasMatch() ? QVersionNumber::fromString(match.captured(1)) : QVersionNumber();
}

PDFUpdateInfo PDFUpdateChecker::parseRelease(const QByteArray& data)
{
    const QJsonObject release = QJsonDocument::fromJson(data).object();

    if (release.value(QLatin1String("draft")).toBool() || release.value(QLatin1String("prerelease")).toBool())
    {
        return PDFUpdateInfo();
    }

    PDFUpdateInfo info;
    info.version = parseVersion(release.value(QLatin1String("tag_name")).toString());
    info.pageUrl = QUrl(release.value(QLatin1String("html_url")).toString(), QUrl::StrictMode);

    if (info.version.isNull() || !isTrustedUrl(info.pageUrl))
    {
        return PDFUpdateInfo();
    }

    const QJsonArray assets = release.value(QLatin1String("assets")).toArray();
    for (const QJsonValue& value : assets)
    {
        const QJsonObject asset = value.toObject();
        const QUrl url(asset.value(QLatin1String("browser_download_url")).toString(), QUrl::StrictMode);

        if (url.path().endsWith(QLatin1String(".msi"), Qt::CaseInsensitive) && isTrustedUrl(url))
        {
            info.installerUrl = url;
            break;
        }
    }

    return info;
}

bool PDFUpdateChecker::isTrustedUrl(const QUrl& url)
{
    if (!url.isValid() ||
        url.scheme() != QLatin1String("https") ||
        url.host() != QLatin1String("github.com") ||
        url.port() != -1 ||
        !url.userInfo().isEmpty())
    {
        return false;
    }

    // Name of the project can be changed, but its owner not
    static const QRegularExpression expression(QStringLiteral("^/Archiwares/[A-Za-z0-9._-]+/releases/[^\\\\]+$"), QRegularExpression::CaseInsensitiveOption);

    const QString path = url.path(QUrl::FullyDecoded);
    return expression.match(path).hasMatch() && !path.contains(QLatin1String(".."));
}

void PDFUpdateChecker::startRequest()
{
    Q_ASSERT(!m_request);

    m_request = new PDFUpdateRequest(m_checkUrl, this);
    connect(m_request, &QThread::finished, this, &PDFUpdateChecker::onRequestFinished);
    m_request->start(QThread::LowPriority);
}

void PDFUpdateChecker::onRequestFinished()
{
    PDFUpdateRequest* request = std::exchange(m_request, nullptr);
    const bool isManual = std::exchange(m_isManual, false);

    PDFUpdateInfo info;
    bool isValid = request->isAnswered();

    if (isValid && !request->getData().isEmpty())
    {
        info = parseRelease(request->getData());
        isValid = info.isValid();
    }

    request->deleteLater();

    if (isValid)
    {
        saveLastResult(info);
    }

    if (!isManual)
    {
        if (isValid)
        {
            announceAutomatically(info);
        }
    }
    else if (!isValid)
    {
        Q_EMIT failed();
    }
    else if (isNewer(info))
    {
        Q_EMIT updateAvailable(info);
    }
    else
    {
        Q_EMIT upToDate();
    }
}

void PDFUpdateChecker::announceAutomatically(const PDFUpdateInfo& info)
{
    if (isNewer(info) && !isPostponed(info))
    {
        Q_EMIT updateAvailable(info);
    }
}

bool PDFUpdateChecker::isNewer(const PDFUpdateInfo& info) const
{
    // Trailing zeros are not significant (1.8 is the same version as 1.8.0.0)
    return info.isValid() && info.version.normalized() > m_currentVersion.normalized();
}

PDFUpdateInfo PDFUpdateChecker::loadLastResult(QDateTime* checkTime)
{
    const QSettings settings = PDFUpdateCheckerHelper::getSettings();
    *checkTime = settings.value(PDFUpdateCheckerHelper::KEY_CHECK_TIME).toDateTime();

    PDFUpdateInfo info;
    info.version = parseVersion(settings.value(PDFUpdateCheckerHelper::KEY_VERSION).toString());
    info.installerUrl = QUrl(settings.value(PDFUpdateCheckerHelper::KEY_INSTALLER_URL).toString(), QUrl::StrictMode);
    info.pageUrl = QUrl(settings.value(PDFUpdateCheckerHelper::KEY_PAGE_URL).toString(), QUrl::StrictMode);

    if (!isTrustedUrl(info.installerUrl))
    {
        info.installerUrl = QUrl();
    }

    if (!isTrustedUrl(info.pageUrl))
    {
        info.pageUrl = QUrl();
    }

    return info;
}

void PDFUpdateChecker::saveLastResult(const PDFUpdateInfo& info)
{
    QSettings settings = PDFUpdateCheckerHelper::getSettings();
    settings.setValue(PDFUpdateCheckerHelper::KEY_CHECK_TIME, QDateTime::currentDateTimeUtc());
    settings.setValue(PDFUpdateCheckerHelper::KEY_VERSION, info.version.toString());
    settings.setValue(PDFUpdateCheckerHelper::KEY_INSTALLER_URL, info.installerUrl.toString(QUrl::FullyEncoded));
    settings.setValue(PDFUpdateCheckerHelper::KEY_PAGE_URL, info.pageUrl.toString(QUrl::FullyEncoded));
}

bool PDFUpdateChecker::isPostponed(const PDFUpdateInfo& info)
{
    const QSettings settings = PDFUpdateCheckerHelper::getSettings();
    const QVersionNumber version = parseVersion(settings.value(PDFUpdateCheckerHelper::KEY_POSTPONED_VERSION).toString());
    const QDateTime until = settings.value(PDFUpdateCheckerHelper::KEY_POSTPONED_UNTIL).toDateTime();

    if (version.isNull() || !until.isValid() || info.version.normalized() > version.normalized())
    {
        return false;
    }

    // Clock of the computer could have been changed, so check also the maximum
    const QDateTime currentTime = QDateTime::currentDateTimeUtc();
    return currentTime < until && until <= currentTime.addDays(MAXIMUM_POSTPONE_DAYS);
}

PDFUpdateNotice::PDFUpdateNotice(QMainWindow* mainWindow) :
    BaseClass(mainWindow),
    m_mainWindow(mainWindow),
    m_titleLabel(new QLabel(this)),
    m_textLabel(new QLabel(this)),
    m_primaryButton(new QPushButton(this)),
    m_secondaryButton(new QPushButton(this)),
    m_state(State::Checking)
{
    setObjectName("updateNotice");
    hide();

    m_titleLabel->setObjectName("updateNoticeTitle");
    m_titleLabel->setWordWrap(true);
    m_textLabel->setObjectName("updateNoticeText");
    m_textLabel->setWordWrap(true);
    m_textLabel->setAlignment(Qt::AlignLeading | Qt::AlignTop);
    m_primaryButton->setObjectName("updateNoticeButton");
    m_secondaryButton->setObjectName("updateNoticeSecondaryButton");

    // Buttons are accessible by the tabulator, but a click must
    // not take the focus from the document.
    m_primaryButton->setFocusPolicy(Qt::TabFocus);
    m_secondaryButton->setFocusPolicy(Qt::TabFocus);
    m_primaryButton->setAutoDefault(false);
    m_secondaryButton->setAutoDefault(false);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setContentsMargins(0, 10, 0, 0);
    buttonLayout->setSpacing(8);
    buttonLayout->addStretch(1);
    buttonLayout->addWidget(m_secondaryButton);
    buttonLayout->addWidget(m_primaryButton);

    QVBoxLayout* textLayout = new QVBoxLayout();
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(4);
    textLayout->addWidget(m_titleLabel);
    textLayout->addWidget(m_textLabel);
    textLayout->addLayout(buttonLayout);

    // Place for the badge with the picture
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(SHADOW_SIZE + 16, SHADOW_SIZE + 16, SHADOW_SIZE + 16, SHADOW_SIZE + 16);
    layout->setSpacing(0);
    layout->addSpacing(BADGE_SIZE + 14);
    layout->addLayout(textLayout, 1);

    connect(m_primaryButton, &QPushButton::clicked, this, &PDFUpdateNotice::onPrimaryButtonClicked);
    connect(m_secondaryButton, &QPushButton::clicked, this, &PDFUpdateNotice::onSecondaryButtonClicked);

    m_mainWindow->installEventFilter(this);
    if (QWidget* centralWidget = m_mainWindow->centralWidget())
    {
        centralWidget->installEventFilter(this);
    }
}

void PDFUpdateNotice::showChecking()
{
    showState(State::Checking, tr("Checking for updates..."), tr("This takes a few seconds."), QString(), QString());
}

void PDFUpdateNotice::showUpdate(const PDFUpdateInfo& info)
{
    m_info = info;

    const QString text = info.hasInstaller() ? tr("Version %1 is ready. Download the installer, then open it to update.")
                                             : tr("Version %1 is ready. You can get it on its download page.");
    showState(State::Update, tr("An update is available"), text.arg(info.getVersionText()), info.hasInstaller() ? tr("Download") : tr("Open page"), tr("Not now"));
}

void PDFUpdateNotice::showUpToDate()
{
    showState(State::UpToDate, tr("You have the latest version"), tr("%1 is up to date.").arg(QGuiApplication::applicationDisplayName()), tr("OK"), QString());
}

void PDFUpdateNotice::showFailed()
{
    showState(State::Failed, tr("Could not check for updates"), tr("Check your internet connection, then try again."), tr("Try again"), tr("Close"));
}

bool PDFUpdateNotice::eventFilter(QObject* watched, QEvent* event)
{
    switch (event->type())
    {
        case QEvent::Resize:
        case QEvent::Move:
        case QEvent::LayoutRequest:
            if (!isHidden())
            {
                updatePosition();
            }
            break;

        case QEvent::ChildAdded:
            if (watched == m_mainWindow && !isHidden())
            {
                raise();
            }
            break;

        default:
            break;
    }

    return BaseClass::eventFilter(watched, event);
}

void PDFUpdateNotice::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    using Theme = pdf::PDFModernTheme;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);

    const QRectF cardRect = getCardRect();
    constexpr qreal radius = 8.0;

    // Soft shadow, which is slightly moved down
    for (int i = SHADOW_SIZE; i > 0; --i)
    {
        const qreal strength = 1.0 - qreal(i) / qreal(SHADOW_SIZE + 1);
        painter.setBrush(QColor::fromRgbF(0.0f, 0.0f, 0.0f, float(0.035 * strength)));
        painter.drawRoundedRect(cardRect.adjusted(-i, -i + 4, i, i).intersected(QRectF(rect())), radius + i, radius + i);
    }

    painter.setPen(QPen(Theme::getColor(Theme::Color::Stroke), 1.0));
    painter.setBrush(Theme::getColor(Theme::Color::Menu));
    painter.drawRoundedRect(cardRect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    // Badge with the picture
    QRectF badgeRect(cardRect.left() + 16, cardRect.top() + 16, BADGE_SIZE, BADGE_SIZE);
    if (layoutDirection() == Qt::RightToLeft)
    {
        badgeRect.moveRight(cardRect.right() - 16);
    }

    const bool isAccented = m_state == State::Update || m_state == State::UpToDate;
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::getColor(isAccented ? Theme::Color::Accent : Theme::Color::Button));
    painter.drawEllipse(badgeRect);

    painter.translate(badgeRect.center());
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(Theme::getColor(isAccented ? Theme::Color::AccentText : Theme::Color::Text2), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

    QPainterPath path;
    switch (m_state)
    {
        case State::Update:
            // Arrow to the tray
            path.moveTo(0.0, -8.0);
            path.lineTo(0.0, 3.0);
            path.moveTo(-4.5, -1.5);
            path.lineTo(0.0, 3.0);
            path.lineTo(4.5, -1.5);
            path.moveTo(-7.0, 7.5);
            path.lineTo(7.0, 7.5);
            break;

        case State::UpToDate:
            path.moveTo(-6.5, 0.5);
            path.lineTo(-2.0, 5.0);
            path.lineTo(6.5, -4.5);
            break;

        case State::Checking:
            // Three dots
            for (const qreal x : { -6.0, 0.0, 6.0 })
            {
                path.moveTo(x, 0.0);
                path.lineTo(x + 0.01, 0.0);
            }
            break;

        case State::Failed:
            path.moveTo(0.0, -7.0);
            path.lineTo(0.0, 1.5);
            path.moveTo(0.0, 6.5);
            path.lineTo(0.01, 6.5);
            break;
    }
    painter.drawPath(path);
}

void PDFUpdateNotice::showState(State state, const QString& title, const QString& text, const QString& primaryText, const QString& secondaryText)
{
    m_state = state;
    m_titleLabel->setText(title);
    m_textLabel->setText(text);
    m_primaryButton->setText(primaryText);
    m_primaryButton->setVisible(!primaryText.isEmpty());
    m_secondaryButton->setText(secondaryText);
    m_secondaryButton->setVisible(!secondaryText.isEmpty());
    setAccessibleName(title);
    setAccessibleDescription(text);

    show();
    updatePosition();
    raise();
    update();
}

void PDFUpdateNotice::onPrimaryButtonClicked()
{
    switch (m_state)
    {
        case State::Update:
            hide();
            Q_EMIT downloadRequested(m_info);
            break;

        case State::Failed:
            Q_EMIT retryRequested();
            break;

        case State::Checking:
        case State::UpToDate:
            hide();
            break;
    }
}

void PDFUpdateNotice::onSecondaryButtonClicked()
{
    hide();

    if (m_state == State::Update)
    {
        Q_EMIT postponeRequested(m_info);
    }
}

void PDFUpdateNotice::updatePosition()
{
    const QWidget* centralWidget = m_mainWindow->centralWidget();
    const QRect area = centralWidget ? centralWidget->geometry() : m_mainWindow->rect();

    // Card must fit also to a narrow window
    const int width = qMax(minimumSizeHint().width(), qMin(CARD_WIDTH, m_mainWindow->width() - 2 * CARD_DISTANCE) + 2 * SHADOW_SIZE);
    const int height = layout()->hasHeightForWidth() ? layout()->totalHeightForWidth(width) : sizeHint().height();
    const int offset = CARD_DISTANCE - SHADOW_SIZE;
    const int x = qMax(0, area.right() + 1 - offset - width);
    const int y = qMax(0, area.bottom() + 1 - offset - height);

    setGeometry(x, y, width, height);
}

QRect PDFUpdateNotice::getCardRect() const
{
    return rect().adjusted(SHADOW_SIZE, SHADOW_SIZE, -SHADOW_SIZE, -SHADOW_SIZE);
}

}   // namespace pdfviewer
