#include "Account/OAuth.hpp"
#include "AppContext/AppCredentials.hpp"

#include <QDesktopServices>
#include <QHostAddress>
#include <QUuid>
#include <QUrl>

MicrosoftAuth::MicrosoftAuth(QObject *parent)
    : QObject(parent), network(this), oauth(&network, this),
      handler(QHostAddress::LocalHost, 0, this) {
  // 仅在用户发起登录时监听回环地址。
  handler.close();
  // 应用注册需配置桌面客户端回调 http://localhost/。
  // 微软对 localhost 回调忽略端口，允许使用系统分配的空闲端口。
  handler.setCallbackHost(QStringLiteral("localhost"));
  handler.setCallbackPath(QStringLiteral("/"));
  handler.setCallbackText(QStringLiteral(
      "<html><body>Sign-in response received. You can return to ZML.</body></html>"));
  oauth.setReplyHandler(&handler);
  oauth.setClientIdentifier(AppCredentials::Microsoft::clientId);
  oauth.setAuthorizationUrl(QUrl(QStringLiteral(
      "https://login.microsoftonline.com/consumers/oauth2/v2.0/authorize")));
  const QUrl tokenUrl(QStringLiteral(
      "https://login.microsoftonline.com/consumers/oauth2/v2.0/token"));
  oauth.setTokenUrl(tokenUrl);
  oauth.setRequestedScopeTokens({QByteArrayLiteral("XboxLive.signin"),
                                 QByteArrayLiteral("offline_access")});
  oauth.setPkceMethod(QOAuth2AuthorizationCodeFlow::PkceMethod::S256);
  // 令牌交由调用方管理，避免后台刷新产生未交付的新令牌。
  oauth.setAutoRefresh(false);
  network.setTransferTimeout(30000);
  oauth.setModifyParametersFunction(
      [](QAbstractOAuth::Stage stage,
             QMultiMap<QString, QVariant> *parameters) {
        if (stage == QAbstractOAuth::Stage::RequestingAuthorization) {
          parameters->replace(QStringLiteral("prompt"),
                              QStringLiteral("select_account"));
        }
      });

  connect(&oauth, &QAbstractOAuth::authorizeWithBrowser, this,
          [this](const QUrl &url) {
            if (!QDesktopServices::openUrl(url))
              fail(tr("无法打开登录浏览器。"));
          });
  connect(&oauth, &QAbstractOAuth::granted, this, &MicrosoftAuth::onGranted);
  connect(&oauth, &QAbstractOAuth::requestFailed, this,
          [this](QAbstractOAuth::Error error) {
            fail(tr("微软认证请求失败（错误码 %1）。").arg(static_cast<int>(error)));
          });
  connect(&oauth, &QAbstractOAuth2::serverReportedErrorOccurred, this,
          [this](const QString &error, const QString &, const QUrl &) {
            // 不转发服务端原始描述或 URL，避免敏感响应进入日志。
            fail(error == QStringLiteral("access_denied")
                     ? tr("微软登录已取消或未获授权。")
                     : tr("微软服务器拒绝了认证请求。"));
          });
}

void MicrosoftAuth::aquire() {
  if (acquiring)
    return;

  acquiring = true;
  if (!handler.listen(QHostAddress::LocalHost, 0)) {
    fail(tr("无法监听本地登录回调端口。"));
    return;
  }
  // 清除旧令牌，避免新响应缺字段时误用上一个账号的数据。
  oauth.setToken({});
  oauth.setRefreshToken({});
  oauth.setState(QUuid::createUuid().toString(QUuid::Id128));
  oauth.grant();
}

void MicrosoftAuth::onGranted() {
  if (!acquiring)
    return;
  const QString refreshToken = oauth.refreshToken();
  const QString accessToken = oauth.token();
  if (refreshToken.isEmpty() || accessToken.isEmpty()) {
    fail(tr("微软认证响应缺少访问令牌或刷新令牌。"));
    return;
  }
  acquiring = false;
  handler.close();
  emit aquired(refreshToken, accessToken);
}

void MicrosoftAuth::fail(const QString &message) {
  if (!acquiring)
    return;
  acquiring = false;
  handler.close();
  emit failed(message);
}
