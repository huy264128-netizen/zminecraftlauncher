#include "AppContext/AppContext.hpp"
#include <QStandardPaths>
#include <qdir.h>
#include <qjsonarray.h>
#include <qjsonobject.h>
#include <qstandardpaths.h>
#include <QSysInfo>
#include <qsysinfo.h>
AppContext::AppContext(){
    // 使用 Qt 的应用配置目录，集中确定各配置文件的位置。
    launcherProfileDir=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    launcherProfileDir.mkpath(".");
    launcherConfig=launcherProfileDir.filePath("launcher.json");
    javaConfig=launcherProfileDir.filePath("java.json");
    dotMinecraftConfig=launcherProfileDir.filePath("dotMinecraft.json");
    osName=QSysInfo::prettyProductName();
    osType=QSysInfo::kernelType();
    osVersion=QSysInfo::kernelVersion();
    cpuArch=QSysInfo::currentCpuArchitecture();
    requireInit = !QFile::exists(launcherConfig);

    const QString onlineFile = launcherProfileDir.filePath("onlineProfiles.json");
    auto onlineManager = std::make_unique<ArrayConfigManager<MicrosoftOnlineProfile>>(
        onlineFile, OnlineProfiles);
    configManagers.emplace_back(std::move(onlineManager));

    const QString offlineFile = launcherProfileDir.filePath("offlineProfiles.json");
    auto offlineManager = std::make_unique<ArrayConfigManager<OfflineProfile>>(
        offlineFile, OfflineProfiles);
    configManagers.emplace_back(std::move(offlineManager));

    // 两种账号分别加载；缺失文件由管理器保留列表默认值。
    readConfig();
}
void AppContext::readConfig(){
    for (const auto &manager : configManagers)
        manager->read();
}
void AppContext::writeConfig(){
    for (const auto &manager : configManagers)
        manager->write();
}
