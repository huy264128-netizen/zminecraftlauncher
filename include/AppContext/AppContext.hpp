#pragma once

#include "Account/Profile.hpp"
#include "AppContext/ConfigManager.hpp"
#include <QDir>
#include <QList>
#include <QString>
#include <memory>
#include <vector>
#include <qchar.h>
#include <qdir.h>
#include <qdirlisting.h>
#include <qlist.h>
// 已发现的 Java 运行时信息；path 指向对应的安装目录。
struct jvmInfo {
  QDir path;
  QString version;
  QString name;
};
// 用户配置的 Minecraft 游戏目录。
struct MinecraftDir {
  QDir path;
};
// 保存启动器运行环境、账号列表及其配置管理器。
class AppContext {
public:
  // Qt 提供的当前系统与 CPU 信息。
  QString osName;
  QString osType;
  QString osVersion;
  QString cpuArch;
  QList<jvmInfo> jvmList;
  QList<std::unique_ptr<Profile>> profiles;
  QList<MicrosoftOnlineProfile> OnlineProfiles;
  QList<OfflineProfile> OfflineProfiles;
  QList<MinecraftDir> minecraftDirs;
  // 所有配置文件都位于 Qt 的 AppConfigLocation 下。
  QDir launcherProfileDir;
  QString javaConfig;
  QString launcherConfig;
  QString dotMinecraftConfig;
  bool requireInit=false;
  AppContext();
  // 读写已注册的账号列表；JVM 扫描仍是预留接口。
  void writeConfig();
  void readConfig();
  void scanJvm();

private:
  // 管理器持有账号列表的引用，因此必须先于账号列表销毁。
  std::vector<std::unique_ptr<ConfigManager>> configManagers;
};
