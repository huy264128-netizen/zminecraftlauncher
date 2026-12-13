#pragma once
#include <QNetworkAccessManager>
#include <QOAuth2AuthorizationCodeFlow>
#include <QOAuthHttpServerReplyHandler>
#include <QObject>
#include <QString>

// 仅获取微软令牌；Xbox Live、XSTS 和 Minecraft 令牌需后续交换。
// 在所属 Qt 线程调用，并保持对象存活到认证完成。
class MicrosoftAuth final : public QObject {
  Q_OBJECT

  QNetworkAccessManager network;
  QOAuth2AuthorizationCodeFlow oauth;
  QOAuthHttpServerReplyHandler handler;
  bool acquiring = false;

public:
  explicit MicrosoftAuth(QObject *parent = nullptr);
  // 打开系统浏览器；认证期间重复调用会被忽略。
  void aquire();

private:
  void onGranted();
  void fail(const QString &message);

signals:
  // accessToken 是微软访问令牌，refreshToken 应交给 Keychain 保存。
  void aquired(QString refreshToken, QString accessToken);
  void failed(QString message);
};
