#include "Download/DownloadTask.hpp"

#include <utility>

DownloadTask::DownloadTask(QStringList urls, QString directory, QString fileName)
    : urls_(std::move(urls)), directory_(std::move(directory)),
      fileName_(std::move(fileName)) {}
