#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <functional>

// 平台安装入口；Linux 使用包管理器，Windows 下载到启动器本地数据目录。
// 调用者应保留安装器直到完成回调，避免中断包管理器事务。
class AriaInstaller : public QObject {
public:
  using Completion = std::function<void(bool, const QString &)>;
  explicit AriaInstaller(QObject *parent = nullptr);

  // Windows 优先查找启动器安装的本地副本，再查找 PATH。
  static QString executablePath();
  void install(Completion done);

private:
  QProcess process_;
  Completion pending_;
  void finish(bool success, const QString &error);
};
