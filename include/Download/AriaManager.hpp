#pragma once

#include "Download/AriaInstaller.hpp"
#include "Download/DownloadManager.hpp"
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QProcess>
#include <QTemporaryFile>
#include <QTimer>
#include <functional>
#include <memory>
#include <vector>

// 自行管理 aria2c 子进程，通过仅监听本机的 JSON-RPC 操作下载任务。
class AriaManager final : public DownloadManager {
  Q_OBJECT
public:
  using Completion = std::function<void(bool, const QString &)>;
  using RpcCompletion = std::function<void(const QJsonValue &, const QString &)>;

  explicit AriaManager(QObject *parent = nullptr);
  ~AriaManager() override;

  bool isReady() const { return ready_; }
  // 仅在缺少 aria2c 时请求平台安装，完成后通过回调返回结果。
  void installAria2(Completion done);
  // 检测、按需安装并启动私有 RPC 进程；同一启动过程可等待多个回调。
  void ensureReady(Completion done);
  // params 不包含认证令牌，管理器会自动添加。
  void sendRpc(const QString &method, const QJsonArray &params,
               RpcCompletion done);
  DownloadTaskPtr download(QStringList urls, QString directory,
                           QString fileName = {}) override;
  void refreshTask(const DownloadTaskPtr &task) override;

signals:
  void engineStopped(const QString &reason);

private:
  QNetworkAccessManager network_;
  QProcess ariaProcess_;
  AriaInstaller installer_;
  QTimer startupTimer_;
  QElapsedTimer startupElapsed_;
  std::unique_ptr<QTemporaryFile> rpcConfig_;
  std::vector<Completion> pendingReady_;
  QString rpcSecret_;
  quint16 rpcPort_ = 0;
  quint64 nextRequestId_ = 0;
  quint64 startupEpoch_ = 0;
  bool ready_ = false;
  bool starting_ = false;
  bool probing_ = false;

  void startAria();
  void probeAria();
  void finishStartup(bool success, const QString &error = {});
  void postRpc(const QString &method, const QJsonArray &params,
               RpcCompletion done);
};
