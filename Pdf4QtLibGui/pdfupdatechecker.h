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


#ifndef PDFUPDATECHECKER_H
#define PDFUPDATECHECKER_H

#include "pdfviewerglobal.h"

#include <QDateTime>
#include <QObject>
#include <QUrl>
#include <QVersionNumber>
#include <QWidget>

class QLabel;
class QMainWindow;
class QPushButton;

namespace pdfviewer
{
class PDFUpdateRequest;

/// Published version of the application
struct PDF4QTLIBGUILIBSHARED_EXPORT PDFUpdateInfo
{
    /// Returns true, if the information is complete
    bool isValid() const { return !version.isNull() && pageUrl.isValid(); }

    /// Returns true, if the installer for this operating system is available
    bool hasInstaller() const;

    /// Returns the address of the installer for this operating system, or the
    /// address of the page of the version, if there is no such installer.
    const QUrl& getDownloadUrl() const { return hasInstaller() ? installerUrl : pageUrl; }

    /// Returns version for the user, for example 1.8.0 (the fourth number is
    /// displayed only, if it is not zero).
    QString getVersionText() const;

    QVersionNumber version;
    QUrl installerUrl;  ///< Windows installer, can be empty
    QUrl pageUrl;       ///< Page of the version
};

/// Looks for a newer version of the application on the page of the project at GitHub.
/// Only the information about the latest published version is requested, nothing
/// is downloaded or installed, and nothing about the user or the documents is sent.
class PDF4QTLIBGUILIBSHARED_EXPORT PDFUpdateChecker : public QObject
{
    Q_OBJECT

private:
    using BaseClass = QObject;

public:
    explicit PDFUpdateChecker(QObject* parent);
    virtual ~PDFUpdateChecker() override;

    /// Checks for the update without bothering the user: failures are silent, a postponed
    /// version is not announced and the result of the last check is used, if it is recent.
    void checkAutomatically();

    /// Checks for the update, when the user wants it. A signal with the result is always emitted.
    void checkNow();

    /// Do not announce the version automatically in the given number of days
    /// \param info Version (newer versions are announced immediately)
    /// \param days Number of days
    void postpone(const PDFUpdateInfo& info, int days);

    /// Returns true, if check is in progress
    bool isActive() const { return m_request != nullptr; }

    /// Sets the version, which is compared with the published one
    void setCurrentVersion(const QVersionNumber& version) { m_currentVersion = version; }

    /// Sets the address, from which the information about the latest version is read
    void setCheckUrl(const QUrl& url) { m_checkUrl = url; }

    /// Parses the version from the name of the tag, for example v1.8.0. If the tag
    /// does not contain a version, then null version is returned.
    /// \param tag Name of the tag
    static QVersionNumber parseVersion(const QString& tag);

    /// Parses the answer of GitHub. If it is not a published version,
    /// or addresses are not trusted, then invalid information is returned.
    /// \param data Data in the json format
    static PDFUpdateInfo parseRelease(const QByteArray& data);

    /// Returns true, if the address leads to the published versions of the project
    /// \param url Address
    static bool isTrustedUrl(const QUrl& url);

    /// Maximal number of days, for which a version can be postponed
    static constexpr int MAXIMUM_POSTPONE_DAYS = 30;

signals:
    void updateAvailable(const pdfviewer::PDFUpdateInfo& info);
    void upToDate();
    void failed();

private:
    void startRequest();
    void onRequestFinished();
    void announceAutomatically(const PDFUpdateInfo& info);
    bool isNewer(const PDFUpdateInfo& info) const;

    static PDFUpdateInfo loadLastResult(QDateTime* checkTime);
    static void saveLastResult(const PDFUpdateInfo& info);
    static bool isPostponed(const PDFUpdateInfo& info);

    PDFUpdateRequest* m_request;
    QVersionNumber m_currentVersion;
    QUrl m_checkUrl;
    bool m_isManual;
};

/// Small card in the bottom right corner of the main window, which
/// informs about the updates. It never takes the keyboard focus.
class PDF4QTLIBGUILIBSHARED_EXPORT PDFUpdateNotice : public QWidget
{
    Q_OBJECT

private:
    using BaseClass = QWidget;

public:
    explicit PDFUpdateNotice(QMainWindow* mainWindow);

    void showChecking();
    void showUpdate(const PDFUpdateInfo& info);
    void showUpToDate();
    void showFailed();

    virtual bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void downloadRequested(const pdfviewer::PDFUpdateInfo& info);
    void postponeRequested(const pdfviewer::PDFUpdateInfo& info);
    void retryRequested();

protected:
    virtual void paintEvent(QPaintEvent* event) override;

private:
    enum class State
    {
        Checking,
        Update,
        UpToDate,
        Failed
    };

    void showState(State state, const QString& title, const QString& text, const QString& primaryText, const QString& secondaryText);
    void onPrimaryButtonClicked();
    void onSecondaryButtonClicked();
    void updatePosition();

    /// Returns rectangle of the visible card (without the shadow)
    QRect getCardRect() const;

    static constexpr int SHADOW_SIZE = 14;
    static constexpr int CARD_WIDTH = 372;
    static constexpr int CARD_DISTANCE = 24;
    static constexpr int BADGE_SIZE = 36;

    QMainWindow* m_mainWindow;
    QLabel* m_titleLabel;
    QLabel* m_textLabel;
    QPushButton* m_primaryButton;
    QPushButton* m_secondaryButton;
    PDFUpdateInfo m_info;
    State m_state;
};

}   // namespace pdfviewer

#endif // PDFUPDATECHECKER_H
