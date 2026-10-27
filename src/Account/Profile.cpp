#include "Account/Profile.hpp"
#include "AppContext/ConfigManager.hpp"

#include <QDebug>

MicrosoftOnlineProfile::MicrosoftOnlineProfile() { type = ProfileType::online; }

void MicrosoftOnlineProfile::configureConfig(
    ArrayConfigManager<MicrosoftOnlineProfile> &manager) {
  manager.bindKeychainIdentity("uuid", &MicrosoftOnlineProfile::uuid);
  manager.bind("username", &MicrosoftOnlineProfile::username);
  manager.bind("xuid", &MicrosoftOnlineProfile::xuid);
  manager.bind("displayName", &MicrosoftOnlineProfile::displayName);
  manager.bind("description", &MicrosoftOnlineProfile::discription);
  manager.setKeychainNamespace("ZMinecraftLauncher", "onlineProfiles");
  manager.bindKeychain("refreshToken", &MicrosoftOnlineProfile::refreshToken);
}

QStringList MicrosoftOnlineProfile::getModernArguments() {
  qWarning() << "Microsoft account launch arguments are not implemented";
  return {};
}

QStringList MicrosoftOnlineProfile::getLegacyArguments() {
  qWarning() << "Microsoft account launch arguments are not implemented";
  return {};
}

void MicrosoftOnlineProfile::updateStatus() {
  qWarning() << "Microsoft account status refresh is not implemented";
}

OfflineProfile::OfflineProfile() {
  type = ProfileType::offline;
  supportModernBoot = true;
}

void OfflineProfile::configureConfig(ArrayConfigManager<OfflineProfile> &manager) {
  manager.bind("uuid", &OfflineProfile::uuid);
  manager.bind("username", &OfflineProfile::username);
  manager.bind("displayName", &OfflineProfile::displayName);
  manager.bind("description", &OfflineProfile::discription);
}

QStringList OfflineProfile::getModernArguments() {
  if (username.isEmpty() || uuid.isNull()) {
    qWarning() << "Offline account requires a username and UUID";
    return {};
  }

  // 这些是账号相关的游戏参数；版本、游戏目录和资源路径由启动流程补齐。
  return {QStringLiteral("--username"), username,
          QStringLiteral("--uuid"), uuid.toString(QUuid::Id128),
          QStringLiteral("--accessToken"), QStringLiteral("0"),
          QStringLiteral("--userType"), QStringLiteral("offline")};
}

QStringList OfflineProfile::getLegacyArguments() {
  qWarning() << "Offline account launch arguments are not implemented";
  return {};
}

void OfflineProfile::updateStatus() {}
