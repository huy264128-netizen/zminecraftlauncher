#include "Account/Profile.hpp"
#include <QDir>
#include <QList>
#include <QString>
#include <memory>
#include <qchar.h>
#include <qdir.h>
#include <qdirlisting.h>
#include <qlist.h>
struct jvmInfo {
  QDir path;
  QString version;
  QString name;
};
struct MinecraftDir {
  QDir path;
};
class AppContext {
public:
  QString osName;
  QString osType;
  QString osVersion;
  QString cpuArch;
  QList<jvmInfo> jvmList;
  QList<std::unique_ptr<Profile>> profiles;
  QList<MinecraftDir> minecraftDirs;
  QDir launcherProfileDir;
  QString javaConfig;
  QString launcherConfig;
  QString dotMinecraftConfig;
  bool requireInit=false;
  AppContext();
  void writeConfig();
  void readConfig();
  void scanJvm();
};
