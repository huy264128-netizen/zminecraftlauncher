#pragma once

#include "Download/DownloadTask.hpp"
#include <QObject>

// 下载后端接口；任务对象可直接交给 GUI 持有。
class DownloadManager : public QObject {
  Q_OBJECT
public:
  using QObject::QObject;
  ~DownloadManager() override = default;

  virtual DownloadTaskPtr download(QStringList urls, QString directory,
                                   QString fileName = {}) = 0;
  virtual void refreshTask(const DownloadTaskPtr &task) = 0;

signals:
  void taskChanged(DownloadTaskPtr task);
};
