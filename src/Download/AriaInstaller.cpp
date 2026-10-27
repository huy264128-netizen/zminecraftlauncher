#include "Download/AriaInstaller.hpp"

#include <utility>

AriaInstaller::AriaInstaller(QObject *parent) : QObject(parent), process_(this) {
  connect(&process_, &QProcess::errorOccurred, this,
          [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart)
              finish(false, process_.errorString());
          });
  connect(&process_, &QProcess::finished, this,
          [this](int exitCode, QProcess::ExitStatus status) {
            if (!pending_)
              return;
            if (status == QProcess::NormalExit && exitCode == 0 &&
                !executablePath().isEmpty()) {
              finish(true, {});
              return;
            }
            QString detail = QString::fromLocal8Bit(process_.readAll()).trimmed();
            if (detail.size() > 1000)
              detail = detail.right(1000);
            if (exitCode == 126)
              detail = QStringLiteral("用户取消了授权");
            else if (detail.isEmpty())
              detail = QStringLiteral("安装失败，退出码 %1").arg(exitCode);
            finish(false, detail);
          });
}

void AriaInstaller::finish(bool success, const QString &error) {
  if (!pending_)
    return;
  auto done = std::move(pending_);
  pending_ = {};
  done(success, error);
}
