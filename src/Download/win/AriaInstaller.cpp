#include "Download/AriaInstaller.hpp"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QUrl>
#include <memory>
#include <utility>

namespace {
struct WindowsRelease {
  QString folder;
  QUrl url;
  QString archiveRoot;
  QByteArray sha256;
};

// x64 使用上游发布包；ARM64 使用 minnyres 的原生构建，升级时同步更新哈希。
WindowsRelease releaseForArchitecture() {
  const QString arch = QSysInfo::buildCpuArchitecture();
  if (arch == QStringLiteral("x86_64"))
    return {QStringLiteral("aria2-1.37.0-win-64bit-build1"),
            QUrl(QStringLiteral("https://github.com/aria2/aria2/releases/download/"
                                "release-1.37.0/aria2-1.37.0-win-64bit-build1.zip")),
            QStringLiteral("aria2-1.37.0-win-64bit-build1"),
            QByteArrayLiteral("67d015301eef0b612191212d564c5bb0a14b5b9c4796b76454276a4d28d9b288")};
  if (arch == QStringLiteral("arm64") || arch == QStringLiteral("aarch64"))
    return {QStringLiteral("aria2-1.37.0-win-arm64"),
            QUrl(QStringLiteral("https://github.com/minnyres/aria2-windows-arm64/"
                                "releases/download/v1.37.0/aria2_1.37.0_arm64.zip")),
            {},
            QByteArrayLiteral("5694080902fff84c8636e561c48f7a65278e8d4f05efefe953637f60a397c81f")};
  return {};
}

QString toolsDirectory() {
  const QString data = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
  return data.isEmpty() ? QString{} : QDir(data).filePath(QStringLiteral("tools/aria2"));
}

struct DownloadState {
  explicit DownloadState(const QString &directory)
      : staging(QDir(directory).filePath(QStringLiteral(".install-XXXXXX"))),
        archive(staging.filePath(QStringLiteral("aria2.zip"))),
        hash(QCryptographicHash::Sha256) {}

  QTemporaryDir staging;
  QFile archive;
  QCryptographicHash hash;
  QString error;
  qint64 received = 0;
};
} // namespace

QString AriaInstaller::executablePath() {
  const auto release = releaseForArchitecture();
  const QString tools = toolsDirectory();
  if (!release.folder.isEmpty() && !tools.isEmpty()) {
    const QString binary = QDir(tools).filePath(release.folder + QStringLiteral("/aria2c.exe"));
    if (QFileInfo(binary).isFile() && QFileInfo(binary).size() > 0)
      return binary;
  }
  return QStandardPaths::findExecutable(QStringLiteral("aria2c.exe"));
}

void AriaInstaller::install(Completion done) {
  if (!done)
    done = [](bool, const QString &) {};
  if (pending_) {
    done(false, QStringLiteral("aria2 安装正在进行"));
    return;
  }
  if (!executablePath().isEmpty()) {
    done(true, {});
    return;
  }
  const auto release = releaseForArchitecture();
  if (release.folder.isEmpty()) {
    done(false, QStringLiteral("当前 Windows 架构没有配置 aria2 下载包"));
    return;
  }
  const QString tools = toolsDirectory();
  if (tools.isEmpty() || !QDir().mkpath(tools)) {
    done(false, QStringLiteral("无法创建启动器的 aria2 数据目录"));
    return;
  }
  const QString systemRoot = qEnvironmentVariable("SystemRoot");
  const QString powershell = QDir(systemRoot)
                                .filePath(QStringLiteral("System32/WindowsPowerShell/v1.0/powershell.exe"));
  if (systemRoot.isEmpty() || !QFileInfo(systemRoot).isAbsolute() ||
      !QFileInfo(powershell).isFile()) {
    done(false, QStringLiteral("未找到 Windows PowerShell，无法解压 aria2"));
    return;
  }
  auto state = std::make_shared<DownloadState>(tools);
  if (!state->staging.isValid() || !state->archive.open(QIODevice::WriteOnly)) {
    done(false, QStringLiteral("无法创建 aria2 下载临时文件"));
    return;
  }
  pending_ = std::move(done);
  auto *network = new QNetworkAccessManager(this);
  QNetworkRequest request(release.url);
  request.setTransferTimeout(30000);
  request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                       QNetworkRequest::NoLessSafeRedirectPolicy);
  auto *reply = network->get(request);
  const auto consume = [state, reply]() {
    const QByteArray chunk = reply->readAll();
    state->received += chunk.size();
    if (state->received > 32 * 1024 * 1024) {
      state->error = QStringLiteral("aria2 下载包超出大小限制");
      reply->abort();
    } else if (state->archive.write(chunk) != chunk.size()) {
      state->error = state->archive.errorString();
      reply->abort();
    } else {
      state->hash.addData(chunk);
    }
  };
  connect(reply, &QNetworkReply::readyRead, this, consume);
  connect(reply, &QNetworkReply::finished, this,
          [this, network, reply, state, release, tools, powershell, consume]() {
    if (state->error.isEmpty() && reply->error() == QNetworkReply::NoError)
      consume();
    state->archive.close();
    const QString networkError = reply->error() == QNetworkReply::NoError
                                     ? QString{} : reply->errorString();
    reply->deleteLater();
    network->deleteLater();
    if (!state->error.isEmpty() || !networkError.isEmpty()) {
      finish(false, state->error.isEmpty() ? networkError : state->error);
      return;
    }
    if (state->hash.result().toHex() != release.sha256) {
      finish(false, QStringLiteral("aria2 下载包 SHA-256 校验失败"));
      return;
    }

    auto *extractor = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // 路径通过环境变量传递，脚本固定，路径中的引号和空格不会变成脚本代码。
    environment.insert(QStringLiteral("ZML_ARIA_ARCHIVE"), state->archive.fileName());
    environment.insert(QStringLiteral("ZML_ARIA_DESTINATION"),
                       state->staging.filePath(QStringLiteral("unpacked")));
    extractor->setProcessEnvironment(environment);
    extractor->setProcessChannelMode(QProcess::MergedChannels);
    connect(extractor, &QProcess::errorOccurred, this,
            [this, extractor](QProcess::ProcessError error) {
      if (error == QProcess::FailedToStart) {
        const QString detail = extractor->errorString();
        extractor->deleteLater();
        finish(false, detail);
      }
    });
    connect(extractor, &QProcess::finished, this,
            [this, extractor, state, release, tools](int code, QProcess::ExitStatus status) {
      const QString output = QString::fromLocal8Bit(extractor->readAll()).right(1000);
      extractor->deleteLater();
      if (status != QProcess::NormalExit || code != 0) {
        finish(false, QStringLiteral("aria2 解压失败: %1").arg(output));
        return;
      }
      const QString unpacked = state->staging.filePath(
          release.archiveRoot.isEmpty()
              ? QStringLiteral("unpacked")
              : QStringLiteral("unpacked/") + release.archiveRoot);
      if (!QFileInfo(QDir(unpacked).filePath(QStringLiteral("aria2c.exe"))).isFile()) {
        finish(false, QStringLiteral("aria2 压缩包中未找到 aria2c.exe"));
        return;
      }
      const QString target = QDir(tools).filePath(release.folder);
      const QString previous = state->staging.filePath(QStringLiteral("previous"));
      const bool hadPrevious = QFileInfo::exists(target);
      if (hadPrevious && !QDir().rename(target, previous)) {
        finish(false, QStringLiteral("无法替换原有 aria2 安装目录"));
        return;
      }
      if (!QDir().rename(unpacked, target)) {
        if (hadPrevious)
          QDir().rename(previous, target);
        finish(false, QStringLiteral("无法保存 aria2 到启动器数据目录"));
        return;
      }
      finish(true, {});
    });
    extractor->start(powershell,
        {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
         QStringLiteral("-Command"),
         QStringLiteral("$ErrorActionPreference = 'Stop'; Expand-Archive "
                        "-LiteralPath $env:ZML_ARIA_ARCHIVE "
                        "-DestinationPath $env:ZML_ARIA_DESTINATION")});
  });
}
