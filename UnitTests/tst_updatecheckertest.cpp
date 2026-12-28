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


#include <QtTest>

#include <QCoreApplication>
#include <QDir>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

#include "pdfupdatechecker.h"

/// Server on the loopback interface, which answers each request by the same answer
class ReleaseServer : public QTcpServer
{
public:
    explicit ReleaseServer(int status, const QByteArray& body)
    {
        connect(this, &QTcpServer::newConnection, this, [this, status, body]()
        {
            QTcpSocket* socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket, status, body]()
            {
                m_request += socket->readAll();
                if (m_request.endsWith("\r\n\r\n"))
                {
                    ++m_count;
                    m_lastRequest = std::exchange(m_request, QByteArray());
                    socket->write("HTTP/1.1 " + QByteArray::number(status) + " Status\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                    socket->disconnectFromHost();
                }
            });
        });
        listen(QHostAddress::LocalHost);
    }

    QUrl getUrl() const { return QUrl(QString("http://127.0.0.1:%1/latest").arg(serverPort())); }
    int getCount() const { return m_count; }
    const QByteArray& getLastRequest() const { return m_lastRequest; }

private:
    QByteArray m_request;
    QByteArray m_lastRequest;
    int m_count = 0;
};

class UpdateCheckerTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();

    void parseVersion_data();
    void parseVersion();
    void versionText();
    void trustedUrl_data();
    void trustedUrl();
    void parseRelease();

    void updateIsAnnounced();
    void requestContainsNoPersonalData();
    void resultIsRemembered();
    void sameVersionIsUpToDate();
    void nothingIsPublished();
    void failure_data();
    void failure();
    void postponedVersion();
    void manualCheckDuringAutomaticCheck();
    void checkerIsDestroyedDuringRequest();
    void notice();

private:
    static QByteArray createRelease(const QString& version, const QString& base = QString("https://github.com/Archiwares/KunchPDF/releases/"));

    QTemporaryDir m_directory;
};

QByteArray UpdateCheckerTest::createRelease(const QString& version, const QString& base)
{
    return QString("{\"tag_name\":\"v%1\",\"draft\":false,\"prerelease\":false,\"html_url\":\"%2tag/v%1\",\"assets\":["
                   "{\"name\":\"a.zip\",\"browser_download_url\":\"%2download/v%1/a.zip\"},"
                   "{\"name\":\"a.msi\",\"browser_download_url\":\"%2download/v%1/KunchPDF-%1.msi\"}]}").arg(version, base).toUtf8();
}

void UpdateCheckerTest::initTestCase()
{
    QVERIFY(m_directory.isValid());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_directory.path());
    QCoreApplication::setOrganizationName("KunchPDFTest");
    QCoreApplication::setApplicationName("UpdateChecker");
    qunsetenv("PDF4QT_UPDATE_CHECK_URL");
}

void UpdateCheckerTest::init()
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.clear();
}

void UpdateCheckerTest::parseVersion_data()
{
    QTest::addColumn<QString>("tag");
    QTest::addColumn<QString>("version");

    QTest::newRow("plain") << "1.8.0" << "1.8.0";
    QTest::newRow("prefix") << "v1.8.0.1" << "1.8.0.1";
    QTest::newRow("name") << "KunchPDF-1.10" << "1.10";
    QTest::newRow("suffix") << "v2.0.1-final" << "2.0.1";
    QTest::newRow("single number") << "v2" << "";
    QTest::newRow("empty") << "" << "";
    QTest::newRow("text") << "latest" << "";
    QTest::newRow("too many numbers") << "1.2.3.4.5" << "";
    QTest::newRow("huge number") << "1.999999999999" << "";
}

void UpdateCheckerTest::parseVersion()
{
    QFETCH(QString, tag);
    QFETCH(QString, version);

    QCOMPARE(pdfviewer::PDFUpdateChecker::parseVersion(tag).toString(), version);
}

void UpdateCheckerTest::versionText()
{
    pdfviewer::PDFUpdateInfo info;
    info.version = QVersionNumber(1, 8);
    QCOMPARE(info.getVersionText(), QString("1.8.0"));
    info.version = QVersionNumber({ 1, 8, 1, 0 });
    QCOMPARE(info.getVersionText(), QString("1.8.1"));
    info.version = QVersionNumber({ 1, 8, 1, 2 });
    QCOMPARE(info.getVersionText(), QString("1.8.1.2"));
}

void UpdateCheckerTest::trustedUrl_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("isTrusted");

    QTest::newRow("page") << "https://github.com/Archiwares/KunchPDF/releases/tag/v1.8.0" << true;
    QTest::newRow("file") << "https://github.com/Archiwares/KunchPDF/releases/download/v1.8.0/KunchPDF.msi" << true;
    QTest::newRow("renamed project") << "https://github.com/Archiwares/kunch/releases/tag/v1.8.0" << true;
    QTest::newRow("http") << "http://github.com/Archiwares/KunchPDF/releases/tag/v1.8.0" << false;
    QTest::newRow("other host") << "https://example.com/Archiwares/KunchPDF/releases/tag/v1.8.0" << false;
    QTest::newRow("host suffix") << "https://github.com.example.com/Archiwares/KunchPDF/releases/tag/v1.8.0" << false;
    QTest::newRow("user info") << "https://github.com@example.com/Archiwares/KunchPDF/releases/tag/v1.8.0" << false;
    QTest::newRow("port") << "https://github.com:8443/Archiwares/KunchPDF/releases/tag/v1.8.0" << false;
    QTest::newRow("other owner") << "https://github.com/Somebody/KunchPDF/releases/tag/v1.8.0" << false;
    QTest::newRow("other page") << "https://github.com/Archiwares/KunchPDF/issues/1" << false;
    QTest::newRow("parent directory") << "https://github.com/Archiwares/KunchPDF/releases/../../../Somebody/a.msi" << false;
    QTest::newRow("encoded parent directory") << "https://github.com/Archiwares/KunchPDF/releases/%2e%2e/%2e%2e/a.msi" << false;
    QTest::newRow("file scheme") << "file:///C:/Windows/notepad.exe" << false;
    QTest::newRow("empty") << "" << false;
}

void UpdateCheckerTest::trustedUrl()
{
    QFETCH(QString, url);
    QFETCH(bool, isTrusted);

    QCOMPARE(pdfviewer::PDFUpdateChecker::isTrustedUrl(QUrl(url)), isTrusted);
}

void UpdateCheckerTest::parseRelease()
{
    using Checker = pdfviewer::PDFUpdateChecker;

    const pdfviewer::PDFUpdateInfo info = Checker::parseRelease(createRelease("1.9.0"));
    QVERIFY(info.isValid());
    QCOMPARE(info.version, QVersionNumber(1, 9, 0));
    QCOMPARE(info.installerUrl, QUrl("https://github.com/Archiwares/KunchPDF/releases/download/v1.9.0/KunchPDF-1.9.0.msi"));
    QCOMPARE(info.pageUrl, QUrl("https://github.com/Archiwares/KunchPDF/releases/tag/v1.9.0"));
#ifdef Q_OS_WIN
    QCOMPARE(info.getDownloadUrl(), info.installerUrl);
#else
    QCOMPARE(info.getDownloadUrl(), info.pageUrl);
#endif

    // Version without an installer
    const pdfviewer::PDFUpdateInfo pageOnly = Checker::parseRelease("{\"tag_name\":\"v1.9.0\",\"html_url\":\"https://github.com/Archiwares/KunchPDF/releases/tag/v1.9.0\"}");
    QVERIFY(pageOnly.isValid());
    QVERIFY(!pageOnly.hasInstaller());
    QCOMPARE(pageOnly.getDownloadUrl(), pageOnly.pageUrl);

    // Foreign addresses, versions which are not published and damaged data
    QVERIFY(!Checker::parseRelease(createRelease("1.9.0", "https://example.com/Archiwares/KunchPDF/releases/")).isValid());
    QVERIFY(!Checker::parseRelease(createRelease("1.9.0").replace("\"draft\":false", "\"draft\":true")).isValid());
    QVERIFY(!Checker::parseRelease(createRelease("1.9.0").replace("\"prerelease\":false", "\"prerelease\":true")).isValid());
    QVERIFY(!Checker::parseRelease("").isValid());
    QVERIFY(!Checker::parseRelease("[]").isValid());
    QVERIFY(!Checker::parseRelease("<html>error</html>").isValid());
}

void UpdateCheckerTest::updateIsAnnounced()
{
    ReleaseServer server(200, createRelease("1.9.0"));
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCurrentVersion(QVersionNumber({ 1, 8, 0, 0 }));
    checker.setCheckUrl(server.getUrl());

    QSignalSpy spy(&checker, &pdfviewer::PDFUpdateChecker::updateAvailable);
    checker.checkAutomatically();
    QVERIFY(checker.isActive());
    QVERIFY(spy.wait());
    QVERIFY(!checker.isActive());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.front().front().value<pdfviewer::PDFUpdateInfo>().version, QVersionNumber(1, 9, 0));
}

void UpdateCheckerTest::requestContainsNoPersonalData()
{
    ReleaseServer server(200, createRelease("1.9.0"));
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCheckUrl(server.getUrl());

    QSignalSpy spy(&checker, &pdfviewer::PDFUpdateChecker::updateAvailable);
    checker.setCurrentVersion(QVersionNumber(1, 8));
    checker.checkNow();
    QVERIFY(spy.wait());

    const QByteArray request = server.getLastRequest();
    QVERIFY(request.startsWith("GET /latest HTTP/1.1\r\n"));
    QVERIFY(request.contains("User-Agent: KunchPDF\r\n") || request.contains("user-agent: KunchPDF\r\n"));
    QVERIFY(!request.toLower().contains("cookie:"));
    QVERIFY(!request.toLower().contains("referer:"));
}

void UpdateCheckerTest::resultIsRemembered()
{
    ReleaseServer server(200, createRelease("1.9.0"));

    for (int i = 0; i < 2; ++i)
    {
        pdfviewer::PDFUpdateChecker checker(nullptr);
        checker.setCurrentVersion(QVersionNumber(1, 8));
        checker.setCheckUrl(server.getUrl());

        QSignalSpy spy(&checker, &pdfviewer::PDFUpdateChecker::updateAvailable);
        checker.checkAutomatically();
        QTRY_COMPARE(spy.count(), 1);
        QCOMPARE(spy.front().front().value<pdfviewer::PDFUpdateInfo>().installerUrl, QUrl("https://github.com/Archiwares/KunchPDF/releases/download/v1.9.0/KunchPDF-1.9.0.msi"));
    }

    // Application, which was updated in the meantime, announces nothing
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCurrentVersion(QVersionNumber(1, 9));
    QSignalSpy spy(&checker, &pdfviewer::PDFUpdateChecker::updateAvailable);
    checker.checkAutomatically();
    QVERIFY(!checker.isActive());
    QCOMPARE(spy.count(), 0);

    // Server was asked only once
    QCOMPARE(server.getCount(), 1);
}

void UpdateCheckerTest::sameVersionIsUpToDate()
{
    ReleaseServer server(200, createRelease("1.8.0"));
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCurrentVersion(QVersionNumber({ 1, 8, 0, 0 }));
    checker.setCheckUrl(server.getUrl());

    QSignalSpy updateSpy(&checker, &pdfviewer::PDFUpdateChecker::updateAvailable);
    QSignalSpy upToDateSpy(&checker, &pdfviewer::PDFUpdateChecker::upToDate);

    // Automatic check is silent
    checker.checkAutomatically();
    QTRY_VERIFY(!checker.isActive());
    QCOMPARE(upToDateSpy.count(), 0);

    checker.checkNow();
    QVERIFY(upToDateSpy.wait());
    QCOMPARE(updateSpy.count(), 0);
}

void UpdateCheckerTest::nothingIsPublished()
{
    ReleaseServer server(404, "{\"message\":\"Not Found\"}");
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCheckUrl(server.getUrl());

    QSignalSpy spy(&checker, &pdfviewer::PDFUpdateChecker::upToDate);
    checker.checkNow();
    QVERIFY(spy.wait());
}

void UpdateCheckerTest::failure_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("body");

    QTest::newRow("server error") << 500 << QByteArray("{}");
    QTest::newRow("limit of requests") << 403 << QByteArray("{}");
    QTest::newRow("garbage") << 200 << QByteArray("<html></html>");
    QTest::newRow("empty") << 200 << QByteArray();
    QTest::newRow("foreign address") << 200 << createRelease("9.0.0", "https://example.com/");
    QTest::newRow("too large") << 200 << QByteArray(4 * 1024 * 1024, ' ');
}

void UpdateCheckerTest::failure()
{
    QFETCH(int, status);
    QFETCH(QByteArray, body);

    ReleaseServer server(status, body);
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCurrentVersion(QVersionNumber(1, 8));
    checker.setCheckUrl(server.getUrl());

    QSignalSpy updateSpy(&checker, &pdfviewer::PDFUpdateChecker::updateAvailable);
    QSignalSpy failedSpy(&checker, &pdfviewer::PDFUpdateChecker::failed);

    // Automatic check is silent and it is repeated in the next start
    checker.checkAutomatically();
    QTRY_VERIFY(!checker.isActive());
    QCOMPARE(failedSpy.count(), 0);
    checker.checkAutomatically();
    QVERIFY(checker.isActive());
    QTRY_VERIFY(!checker.isActive());

    checker.checkNow();
    QVERIFY(failedSpy.wait());
    QCOMPARE(updateSpy.count(), 0);
}

void UpdateCheckerTest::postponedVersion()
{
    ReleaseServer server(200, createRelease("1.9.0"));
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCurrentVersion(QVersionNumber(1, 8));
    checker.setCheckUrl(server.getUrl());

    QSignalSpy spy(&checker, &pdfviewer::PDFUpdateChecker::updateAvailable);
    checker.checkAutomatically();
    QVERIFY(spy.wait());
    pdfviewer::PDFUpdateInfo info = spy.front().front().value<pdfviewer::PDFUpdateInfo>();

    checker.postpone(info, 3);
    checker.checkAutomatically();
    QTRY_VERIFY(!checker.isActive());
    QCOMPARE(spy.count(), 1);

    // The user wants to know it
    checker.checkNow();
    QVERIFY(spy.wait());
    QCOMPARE(spy.count(), 2);

    // Time is over
    checker.postpone(info, 0);
    checker.checkAutomatically();
    QCOMPARE(spy.count(), 3);

    // Older version was postponed, so the newer one is announced
    info.version = QVersionNumber(1, 8, 5);
    checker.postpone(info, 3);
    checker.checkAutomatically();
    QCOMPARE(spy.count(), 4);
}

void UpdateCheckerTest::manualCheckDuringAutomaticCheck()
{
    ReleaseServer server(200, createRelease("1.8.0"));
    pdfviewer::PDFUpdateChecker checker(nullptr);
    checker.setCurrentVersion(QVersionNumber(1, 8));
    checker.setCheckUrl(server.getUrl());

    QSignalSpy spy(&checker, &pdfviewer::PDFUpdateChecker::upToDate);
    checker.checkAutomatically();
    checker.checkNow();
    QVERIFY(spy.wait());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(server.getCount(), 1);
}

void UpdateCheckerTest::checkerIsDestroyedDuringRequest()
{
    // Server, which never answers
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));

    QElapsedTimer timer;
    for (const int delay : { 0, 1, 20, 200 })
    {
        pdfviewer::PDFUpdateChecker* checker = new pdfviewer::PDFUpdateChecker(nullptr);
        checker->setCheckUrl(QUrl(QString("http://127.0.0.1:%1/").arg(server.serverPort())));
        checker->checkAutomatically();
        QTest::qWait(delay);
        timer.start();
        delete checker;
        QVERIFY(timer.elapsed() < 5000);
    }
}

void UpdateCheckerTest::notice()
{
    QMainWindow window;
    window.setCentralWidget(new QWidget(&window));
    window.resize(1000, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    pdfviewer::PDFUpdateNotice notice(&window);
    QVERIFY(!notice.isVisible());

    const QPushButton* primaryButton = notice.findChild<QPushButton*>("updateNoticeButton");
    const QPushButton* secondaryButton = notice.findChild<QPushButton*>("updateNoticeSecondaryButton");
    const QLabel* textLabel = notice.findChild<QLabel*>("updateNoticeText");
    QVERIFY(primaryButton && secondaryButton && textLabel);

    notice.showChecking();
    QVERIFY(notice.isVisible());
    QVERIFY(!primaryButton->isVisible());
    QVERIFY(!secondaryButton->isVisible());

    const pdfviewer::PDFUpdateInfo info = pdfviewer::PDFUpdateChecker::parseRelease(createRelease("1.9.0"));
    notice.showUpdate(info);
    QVERIFY(textLabel->text().contains("1.9.0"));
    QVERIFY(primaryButton->isVisible() && secondaryButton->isVisible());
    QVERIFY(window.rect().contains(notice.geometry()));

    // Card follows the corner of the window
    const QPoint distance = window.rect().bottomRight() - notice.geometry().bottomRight();
    window.resize(800, 500);
    QTRY_COMPARE(window.rect().bottomRight() - notice.geometry().bottomRight(), distance);

    // Click does not take the focus
    QSignalSpy postponeSpy(&notice, &pdfviewer::PDFUpdateNotice::postponeRequested);
    QSignalSpy downloadSpy(&notice, &pdfviewer::PDFUpdateNotice::downloadRequested);
    QTest::mouseClick(const_cast<QPushButton*>(secondaryButton), Qt::LeftButton);
    QCOMPARE(postponeSpy.count(), 1);
    QVERIFY(!notice.isVisible());
    QVERIFY(!secondaryButton->hasFocus());

    notice.showUpdate(info);
    QTest::mouseClick(const_cast<QPushButton*>(primaryButton), Qt::LeftButton);
    QCOMPARE(downloadSpy.count(), 1);
    QCOMPARE(downloadSpy.front().front().value<pdfviewer::PDFUpdateInfo>().version, info.version);
    QVERIFY(!notice.isVisible());

    QSignalSpy retrySpy(&notice, &pdfviewer::PDFUpdateNotice::retryRequested);
    notice.showFailed();
    QTest::mouseClick(const_cast<QPushButton*>(primaryButton), Qt::LeftButton);
    QCOMPARE(retrySpy.count(), 1);
    QTest::mouseClick(const_cast<QPushButton*>(secondaryButton), Qt::LeftButton);
    QVERIFY(!notice.isVisible());
    QCOMPARE(postponeSpy.count(), 1);

    notice.showUpToDate();
    QVERIFY(!secondaryButton->isVisible());
    QTest::mouseClick(const_cast<QPushButton*>(primaryButton), Qt::LeftButton);
    QVERIFY(!notice.isVisible());
}

QTEST_MAIN(UpdateCheckerTest)

#include "tst_updatecheckertest.moc"
