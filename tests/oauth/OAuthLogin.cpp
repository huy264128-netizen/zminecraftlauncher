#include "Account/OAuth.hpp"

#include <QGuiApplication>
#include <QTimer>
#include <chrono>
#include <iostream>

int main(int argc, char *argv[]) {
  QGuiApplication app(argc, argv);
  // 只输出测试阶段和 MicrosoftAuth 的脱敏错误，避免 Qt 诊断日志包含回调参数。
  qInstallMessageHandler(
      [](QtMsgType, const QMessageLogContext &, const QString &) {});
  MicrosoftAuth auth;
  auto *flow = auth.findChild<QOAuth2AuthorizationCodeFlow *>();
  QObject::connect(
      flow, &QAbstractOAuth::statusChanged, &app,
      [](QAbstractOAuth::Status status) {
        if (status == QAbstractOAuth::Status::TemporaryCredentialsReceived)
          std::cout << "已收到授权码，正在向微软交换令牌。" << std::endl;
      });
  QObject::connect(&auth, &MicrosoftAuth::aquired, &app, [] {
    std::cout << "微软登录成功，已收到访问令牌和刷新令牌，均不保存。"
              << std::endl;
    QCoreApplication::exit(0);
  });
  QObject::connect(&auth, &MicrosoftAuth::failed, &app,
                   [](const QString &error) {
                     std::cerr << error.toStdString() << std::endl;
                     QCoreApplication::exit(1);
                   });
  QTimer::singleShot(std::chrono::minutes(3), &app, [] {
    std::cerr << "等待微软登录超时。" << std::endl;
    QCoreApplication::exit(2);
  });
  std::cout << "请在系统浏览器中完成微软登录，等待测试输出结果。" << std::endl;
  QTimer::singleShot(0, &auth, &MicrosoftAuth::aquire);
  return app.exec();
}
