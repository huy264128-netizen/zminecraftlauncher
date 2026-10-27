#pragma once

#include <QMetaType>
#include <QSharedPointer>
#include <QString>
#include <QStringList>

class AriaManager;

// 下载任务由共享指针持有；GUI 可保存指针并监听管理器的 taskChanged 信号。
// 任务数据与管理器在同一 Qt 线程访问，共享指针只管理对象生命周期。
class DownloadTask {
public:
  enum class State { Waiting, Active, Paused, Complete, Failed, Removed };

  DownloadTask(QStringList urls, QString directory, QString fileName = {});

  const QStringList &urls() const { return urls_; }
  const QString &directory() const { return directory_; }
  const QString &fileName() const { return fileName_; }
  const QString &gid() const { return gid_; }
  const QString &error() const { return error_; }
  State state() const { return state_; }
  qint64 completedBytes() const { return completedBytes_; }
  qint64 totalBytes() const { return totalBytes_; }

private:
  friend class AriaManager;
  QStringList urls_;
  QString directory_;
  QString fileName_;
  QString gid_;
  QString error_;
  State state_ = State::Waiting;
  qint64 completedBytes_ = 0;
  qint64 totalBytes_ = 0;
};

using DownloadTaskPtr = QSharedPointer<DownloadTask>;
Q_DECLARE_METATYPE(DownloadTaskPtr)
