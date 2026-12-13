#include "Account/OAuth.hpp"
#include "AppContext/AppCredentials.hpp"

#include <QCryptographicHash>
#include <QDesktopServices>
#include <QNetworkReply>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QUrlQuery>

class OAuthTest : public QObject {
  Q_OBJECT
  QUrl browserUrl;
  int browserOpens = 0;

private slots:
  void captureBrowser(const QUrl &url) {
    browserUrl = url;
    ++browserOpens;
  }

  void init() {
    browserUrl = QUrl();
    browserOpens = 0;
    QDesktopServices::setUrlHandler("https", this, "captureBrowser");
  }

  void cleanup() { QDesktopServices::unsetUrlHandler("https"); }

  void tokenExchangeAndRetry() {
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    QByteArray tokenResponse = R"({"access_token":"test-access","refresh_token":"test-refresh","token_type":"Bearer","expires_in":3600})";
    QByteArray tokenRequest;
    connect(&server, &QTcpServer::newConnection, this, [&]() {
      auto *socket = server.nextPendingConnection();
      auto buffer = QSharedPointer<QByteArray>::create();
      connect(socket, &QTcpSocket::readyRead, socket, [&, socket, buffer]() {
        buffer->append(socket->readAll());
        const auto headerEnd = buffer->indexOf("\r\n\r\n");
        if (headerEnd < 0)
          return;
        int length = 0;
        for (const auto &line : buffer->left(headerEnd).split('\n')) {
          if (line.toLower().startsWith("content-length:"))
            length = line.mid(line.indexOf(':') + 1).trimmed().toInt();
        }
        if (buffer->size() < headerEnd + 4 + length)
          return;
        tokenRequest = buffer->mid(headerEnd + 4, length);
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: "
                      + QByteArray::number(tokenResponse.size())
                      + "\r\nConnection: close\r\n\r\n" + tokenResponse);
        socket->disconnectFromHost();
      });
      connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    });

    MicrosoftAuth auth;
    auto *flow = auth.findChild<QOAuth2AuthorizationCodeFlow *>();
    auto *handler = auth.findChild<QOAuthHttpServerReplyHandler *>();
    QVERIFY(flow);
    QVERIFY(handler);
    QVERIFY(!handler->isListening());
    QCOMPARE(flow->authorizationUrl().host(), QString("login.microsoftonline.com"));
    QVERIFY(flow->requestedScopeTokens().contains("offline_access"));
    flow->setTokenUrl(QUrl(QString("http://127.0.0.1:%1/token").arg(server.serverPort())));
    QSignalSpy success(&auth, &MicrosoftAuth::aquired);
    QSignalSpy failure(&auth, &MicrosoftAuth::failed);
    QNetworkAccessManager browser;

    auth.aquire();
    QCOMPARE(browserOpens, 1);
    QVERIFY(handler->isListening());
    const QUrlQuery authorization(browserUrl);
    QVERIFY(!AppCredentials::Microsoft::clientId.isEmpty());
    QCOMPARE(authorization.queryItemValue("client_id"), AppCredentials::Microsoft::clientId);
    QCOMPARE(authorization.queryItemValue("code_challenge_method"), QString("S256"));
    const QString firstState = authorization.queryItemValue("state");
    QVERIFY(!firstState.isEmpty());
    auth.aquire();
    QCOMPARE(browserOpens, 1);

    QUrl callback(authorization.queryItemValue("redirect_uri"));
    QCOMPARE(callback.host(), QString("localhost"));
    callback.setHost("127.0.0.1");
    QUrlQuery query;
    query.addQueryItem("state", firstState);
    query.addQueryItem("code", "test-code");
    callback.setQuery(query);
    auto *reply = browser.get(QNetworkRequest(callback));
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    QTRY_COMPARE(success.size(), 1);
    QCOMPARE(failure.size(), 0);
    QCOMPARE(success.first().at(0).toString(), QString("test-refresh"));
    QCOMPARE(success.first().at(1).toString(), QString("test-access"));
    QVERIFY(!handler->isListening());
    const QUrlQuery request(QString::fromUtf8(tokenRequest));
    QCOMPARE(request.queryItemValue("client_id"), AppCredentials::Microsoft::clientId);
    QCOMPARE(request.queryItemValue("redirect_uri", QUrl::FullyDecoded), authorization.queryItemValue("redirect_uri"));
    QCOMPARE(request.queryItemValue("code"), QString("test-code"));
    const auto challenge = QCryptographicHash::hash(
        request.queryItemValue("code_verifier").toLatin1(), QCryptographicHash::Sha256)
        .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
    QCOMPARE(QString::fromLatin1(challenge), authorization.queryItemValue("code_challenge"));

    // 再次登录时不允许沿用前一个账号的刷新令牌。
    tokenResponse = R"({"access_token":"second-access","token_type":"Bearer","expires_in":3600})";
    auth.aquire();
    QCOMPARE(browserOpens, 2);
    const QUrlQuery second(browserUrl);
    QVERIFY(second.queryItemValue("state") != firstState);
    callback = QUrl(second.queryItemValue("redirect_uri"));
    callback.setHost("127.0.0.1");
    query.removeAllQueryItems("state");
    query.addQueryItem("state", second.queryItemValue("state"));
    callback.setQuery(query);
    reply = browser.get(QNetworkRequest(callback));
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    QTRY_COMPARE(failure.size(), 1);
    QCOMPARE(success.size(), 1);
    QVERIFY(!handler->isListening());

    // 失败后仍可重新登录；拒绝授权应结束本次流程。
    auth.aquire();
    QCOMPARE(browserOpens, 3);
    const QUrlQuery third(browserUrl);
    callback = QUrl(third.queryItemValue("redirect_uri"));
    callback.setHost("127.0.0.1");
    query.clear();
    query.addQueryItem("state", third.queryItemValue("state"));
    query.addQueryItem("error", "access_denied");
    callback.setQuery(query);
    reply = browser.get(QNetworkRequest(callback));
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    QTRY_COMPARE(failure.size(), 2);
    QCOMPARE(success.size(), 1);
    QVERIFY(!handler->isListening());
  }
};

QTEST_GUILESS_MAIN(OAuthTest)
#include "OAuthTest.moc"
