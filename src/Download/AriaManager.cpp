#include "Download/AriaManager.hpp"

#include <QDir>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkProxy>
#include <QNetworkRequest>
#include <QPointer>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTcpServer>
#include <QUuid>
#include <utility>

AriaManager::AriaManager(QObject *parent)
    : DownloadManager(parent), network_(this), ariaProcess_(this),
      installer_(this), startupTimer_(this) {
  qRegisterMetaType<DownloadTaskPtr>();
  network_.setProxy(QNetworkProxy::NoProxy);
  startupTimer_.setInterval(100);
  connect(&startupTimer_, &QTimer::timeout, this, &AriaManager::probeAria);
  connect(&ariaProcess_, &QProcess::errorOccurred, this,
          [this](QProcess::ProcessError error) {
            if (starting_ && error == QProcess::FailedToStart)
              finishStartup(false, ariaProcess_.errorString());
          });
  connect(&ariaProcess_, &QProcess::finished, this,
          [this](int exitCode, QProcess::ExitStatus) {
            const QString reason = QStringLiteral("aria2c 已退出，退出码 %1: %2")
                                       .arg(exitCode)
                                       .arg(QString::fromLocal8Bit(
                                           ariaProcess_.readAll()).trimmed());
            if (starting_) {
              finishStartup(false, reason);
            } else if (ready_) {
              ready_ = false;
              emit engineStopped(reason);
            }
          });
}

AriaManager::~AriaManager() {
  startupTimer_.stop();
  ariaProcess_.disconnect(this);
  if (ariaProcess_.state() != QProcess::NotRunning) {
    ariaProcess_.terminate();
    if (!ariaProcess_.waitForFinished(2000)) {
      ariaProcess_.kill();
      ariaProcess_.waitForFinished(1000);
    }
  }
}

void AriaManager::installAria2(Completion done) {
  if (!done)
    done = [](bool, const QString &) {};
  if (!AriaInstaller::executablePath().isEmpty()) {
    if (done) done(true, {});
    return;
  }
  installer_.install(std::move(done));
}

void AriaManager::ensureReady(Completion done) {
  if (ready_) {
    if (done) done(true, {});
    return;
  }
  if (done)
    pendingReady_.push_back(std::move(done));
  if (starting_)
    return;
  starting_ = true;
  ++startupEpoch_;
  installAria2([this](bool ok, const QString &error) {
    if (!ok) {
      finishStartup(false, error);
      return;
    }
    startAria();
  });
}

void AriaManager::startAria() {
  if (ariaProcess_.state() != QProcess::NotRunning) {
    const QSignalBlocker blocker(&ariaProcess_);
    ariaProcess_.kill();
    if (!ariaProcess_.waitForFinished(1000)) {
      finishStartup(false, QStringLiteral("上一个 aria2 进程尚未退出"));
      return;
    }
  }
  const QString binary = AriaInstaller::executablePath();
  if (binary.isEmpty()) {
    finishStartup(false, QStringLiteral("未找到 aria2c"));
    return;
  }

  // 先占用随机本地端口取得端口号，随后交给 aria2c 监听。
  QTcpServer portPicker;
  if (!portPicker.listen(QHostAddress::LocalHost, 0)) {
    finishStartup(false, portPicker.errorString());
    return;
  }
  rpcPort_ = portPicker.serverPort();
  portPicker.close();
  rpcSecret_ = QUuid::createUuid().toString(QUuid::WithoutBraces);

  // 令牌写进仅当前用户可读的临时配置文件，避免出现在进程命令行。
  rpcConfig_ = std::make_unique<QTemporaryFile>(
      QDir::tempPath() + QStringLiteral("/zml-aria-XXXXXX.conf"));
  if (!rpcConfig_->open() ||
      !rpcConfig_->setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
    finishStartup(false, QStringLiteral("无法创建 aria2 RPC 配置文件"));
    return;
  }
  const QByteArray config =
      QStringLiteral("enable-rpc=true\nrpc-listen-all=false\n"
                     "rpc-listen-port=%1\nrpc-secret=%2\n")
          .arg(rpcPort_)
          .arg(rpcSecret_)
          .toUtf8();
  if (rpcConfig_->write(config) != config.size() || !rpcConfig_->flush()) {
    finishStartup(false, QStringLiteral("无法写入 aria2 RPC 配置文件"));
    return;
  }

  ariaProcess_.setProcessChannelMode(QProcess::MergedChannels);
  ariaProcess_.start(binary,
                     {QStringLiteral("--conf-path=%1").arg(rpcConfig_->fileName())});
  startupElapsed_.start();
  startupTimer_.start();
}

void AriaManager::probeAria() {
  if (!starting_)
    return;
  if (startupElapsed_.elapsed() > 7000) {
    finishStartup(false, QStringLiteral("等待 aria2 RPC 启动超时"));
    return;
  }
  if (probing_)
    return;
  if (ariaProcess_.state() != QProcess::Running)
    return;
  probing_ = true;
  const quint64 epoch = startupEpoch_;
  postRpc(QStringLiteral("aria2.getVersion"), {},
          [this, epoch](const QJsonValue &, const QString &error) {
            if (epoch != startupEpoch_)
              return;
            probing_ = false;
            if (starting_ && error.isEmpty())
              finishStartup(true);
          });
}

void AriaManager::finishStartup(bool success, const QString &error) {
  if (!starting_)
    return;
  starting_ = false;
  ready_ = success;
  probing_ = false;
  startupTimer_.stop();
  rpcConfig_.reset();
  if (!success) {
    if (ariaProcess_.state() != QProcess::NotRunning)
      ariaProcess_.kill();
    rpcSecret_.clear();
  }
  auto callbacks = std::move(pendingReady_);
  pendingReady_.clear();
  const QPointer<AriaManager> guard(this);
  for (auto &callback : callbacks) {
    callback(success, error);
    if (!guard)
      return;
  }
}

void AriaManager::postRpc(const QString &method, const QJsonArray &params,
                          RpcCompletion done) {
  if (rpcSecret_.isEmpty() || rpcPort_ == 0) {
    if (done) done({}, QStringLiteral("aria2 RPC 尚未初始化"));
    return;
  }
  QJsonArray arguments = params;
  const QString token = QStringLiteral("token:") + rpcSecret_;
  if (method == QStringLiteral("system.multicall")) {
    // multicall 的授权令牌属于每个子调用，不能放到外层参数里。
    if (arguments.size() != 1 || !arguments[0].isArray()) {
      if (done) done({}, QStringLiteral("system.multicall 需要一个子调用数组"));
      return;
    }
    QJsonArray calls;
    for (const QJsonValue &value : arguments[0].toArray()) {
      if (!value.isObject()) {
        if (done) done({}, QStringLiteral("无效的 RPC 子调用"));
        return;
      }
      QJsonObject call = value.toObject();
      QJsonArray callParams = call.value(QStringLiteral("params")).toArray();
      callParams.prepend(token);
      call.insert(QStringLiteral("params"), callParams);
      calls.append(call);
    }
    arguments = QJsonArray{calls};
  } else {
    arguments.prepend(token);
  }
  QJsonObject request;
  request.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
  request.insert(QStringLiteral("id"), QString::number(++nextRequestId_));
  request.insert(QStringLiteral("method"), method);
  request.insert(QStringLiteral("params"), arguments);

  QNetworkRequest http(QUrl(QStringLiteral("http://127.0.0.1:%1/jsonrpc")
                                .arg(rpcPort_)));
  http.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
  http.setTransferTimeout(5000);
  auto *reply = network_.post(http, QJsonDocument(request).toJson());
  connect(reply, &QNetworkReply::finished, this,
          [reply, done = std::move(done)]() {
            const QByteArray body = reply->readAll();
            const auto networkError = reply->error();
            const QString networkMessage = reply->errorString();
            reply->deleteLater();
            if (!done)
              return;
            if (networkError != QNetworkReply::NoError) {
              done({}, networkMessage);
              return;
            }
            QJsonParseError parseError;
            const QJsonDocument response = QJsonDocument::fromJson(body, &parseError);
            if (parseError.error != QJsonParseError::NoError || !response.isObject()) {
              done({}, QStringLiteral("aria2 RPC 返回了无效 JSON"));
              return;
            }
            const QJsonObject object = response.object();
            if (object.contains(QStringLiteral("error"))) {
              const QJsonObject rpcError = object.value(QStringLiteral("error")).toObject();
              done({}, rpcError.value(QStringLiteral("message")).toString(
                           QStringLiteral("aria2 RPC 请求失败")));
              return;
            }
            if (!object.contains(QStringLiteral("result"))) {
              done({}, QStringLiteral("aria2 RPC 响应缺少 result"));
              return;
            }
            done(object.value(QStringLiteral("result")), {});
          });
}

void AriaManager::sendRpc(const QString &method, const QJsonArray &params,
                          RpcCompletion done) {
  if (!ready_) {
    if (done) done({}, QStringLiteral("aria2 RPC 尚未就绪"));
    return;
  }
  postRpc(method, params, std::move(done));
}

DownloadTaskPtr AriaManager::download(QStringList urls, QString directory,
                                      QString fileName) {
  auto task = DownloadTaskPtr::create(std::move(urls), std::move(directory),
                                      std::move(fileName));
  if (task->urls_.isEmpty()) {
    task->state_ = DownloadTask::State::Failed;
    task->error_ = QStringLiteral("下载地址不能为空");
    emit taskChanged(task);
    return task;
  }
  ensureReady([this, task](bool ok, const QString &error) {
    if (!ok) {
      task->state_ = DownloadTask::State::Failed;
      task->error_ = error;
      emit taskChanged(task);
      return;
    }
    QJsonArray uriArray;
    for (const QString &url : task->urls_)
      uriArray.append(url);
    QJsonObject options;
    if (!task->directory_.isEmpty())
      options.insert(QStringLiteral("dir"), task->directory_);
    if (!task->fileName_.isEmpty())
      options.insert(QStringLiteral("out"), task->fileName_);
    sendRpc(QStringLiteral("aria2.addUri"), {uriArray, options},
            [this, task](const QJsonValue &result, const QString &rpcError) {
              if (!rpcError.isEmpty() || !result.isString()) {
                task->state_ = DownloadTask::State::Failed;
                task->error_ = rpcError.isEmpty()
                                   ? QStringLiteral("aria2 未返回任务 ID")
                                   : rpcError;
              } else {
                task->gid_ = result.toString();
                task->state_ = DownloadTask::State::Waiting;
              }
              if (!task->gid_.isEmpty())
                refreshTask(task);
              emit taskChanged(task);
            });
  });
  return task;
}

void AriaManager::refreshTask(const DownloadTaskPtr &task) {
  if (!task || task->gid_.isEmpty())
    return;
  sendRpc(QStringLiteral("aria2.tellStatus"), {task->gid_},
          [this, task](const QJsonValue &result, const QString &error) {
            if (!error.isEmpty() || !result.isObject()) {
              task->error_ = error.isEmpty()
                                 ? QStringLiteral("aria2 返回了无效任务状态")
                                 : error;
              task->state_ = DownloadTask::State::Failed;
            } else {
              const QJsonObject status = result.toObject();
              task->error_.clear();
              task->completedBytes_ = status.value(QStringLiteral("completedLength"))
                                          .toString().toLongLong();
              task->totalBytes_ = status.value(QStringLiteral("totalLength"))
                                      .toString().toLongLong();
              const QString name = status.value(QStringLiteral("status")).toString();
              if (name == QStringLiteral("complete"))
                task->state_ = DownloadTask::State::Complete;
              else if (name == QStringLiteral("paused"))
                task->state_ = DownloadTask::State::Paused;
              else if (name == QStringLiteral("removed"))
                task->state_ = DownloadTask::State::Removed;
              else if (name == QStringLiteral("waiting"))
                task->state_ = DownloadTask::State::Waiting;
              else if (name == QStringLiteral("error")) {
                task->state_ = DownloadTask::State::Failed;
                task->error_ = status.value(QStringLiteral("errorMessage")).toString();
              } else
                task->state_ = DownloadTask::State::Active;
            }
            emit taskChanged(task);
          });
}
