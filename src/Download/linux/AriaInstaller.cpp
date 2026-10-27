#include "Download/AriaInstaller.hpp"

#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStringList>
#include <utility>

namespace {
struct InstallSpec {
  QString executable;
  QStringList arguments;
};

QHash<QString, QString> readOsRelease() {
  QFile file(QStringLiteral("/etc/os-release"));
  if (!file.open(QIODevice::ReadOnly)) {
    file.setFileName(QStringLiteral("/usr/lib/os-release"));
    if (!file.open(QIODevice::ReadOnly))
      return {};
  }
  QHash<QString, QString> values;
  while (!file.atEnd()) {
    const QString line = QString::fromUtf8(file.readLine()).trimmed();
    const qsizetype equals = line.indexOf('=');
    if (equals <= 0 || line.startsWith('#'))
      continue;
    QString value = line.mid(equals + 1).trimmed();
    if (value.size() >= 2 &&
        ((value.front() == '"' && value.back() == '"') ||
         (value.front() == '\'' && value.back() == '\'')))
      value = value.mid(1, value.size() - 2);
    values.insert(line.left(equals), value);
  }
  return values;
}

// 只使用固定的包管理器与参数；ID_LIKE 按 os-release 规定逐词匹配。
const QHash<QString, InstallSpec> installTable{
    {"debian", {"apt-get", {"install", "-y", "aria2"}}},
    {"ubuntu", {"apt-get", {"install", "-y", "aria2"}}},
    {"fedora", {"dnf", {"install", "-y", "aria2"}}},
    {"rhel", {"dnf", {"install", "-y", "aria2"}}},
    {"centos", {"dnf", {"install", "-y", "aria2"}}},
    {"arch", {"pacman", {"-S", "--needed", "--noconfirm", "aria2"}}},
    {"opensuse", {"zypper", {"--non-interactive", "install", "aria2"}}},
    {"suse", {"zypper", {"--non-interactive", "install", "aria2"}}},
    {"alpine", {"apk", {"add", "aria2"}}},
};
} // namespace

QString AriaInstaller::executablePath() {
  return QStandardPaths::findExecutable("aria2c");
}

void AriaInstaller::install(Completion done) {
  if (pending_ || process_.state() != QProcess::NotRunning) {
    done(false, QStringLiteral("aria2 安装正在进行"));
    return;
  }
  if (!executablePath().isEmpty()) {
    done(true, {});
    return;
  }
  const auto values = readOsRelease();
  QStringList candidates{values.value(QStringLiteral("ID"))};
  candidates.append(values.value(QStringLiteral("ID_LIKE"))
                        .split(QRegularExpression(QStringLiteral("\\s+")),
                               Qt::SkipEmptyParts));
  QString managerPath;
  QStringList arguments;
  for (const QString &candidate : candidates) {
    const auto it = installTable.constFind(candidate.toLower());
    if (it == installTable.cend())
      continue;
    managerPath = QStandardPaths::findExecutable(it->executable);
    if (!managerPath.isEmpty()) {
      arguments = it->arguments;
      break;
    }
  }
  if (managerPath.isEmpty()) {
    done(false, QStringLiteral("未找到受支持的包管理器，请手动安装 aria2"));
    return;
  }
  const QString pkexec = QStandardPaths::findExecutable("pkexec");
  if (pkexec.isEmpty()) {
    done(false, QStringLiteral("未找到 pkexec，请手动安装 aria2"));
    return;
  }

  // QProcess 不经过 shell，pkexec 只提升固定包管理器进程的权限。
  pending_ = std::move(done);
  process_.setProcessChannelMode(QProcess::MergedChannels);
  process_.start(pkexec,
                 QStringList{QStringLiteral("--disable-internal-agent"), managerPath} +
                     arguments);
}
