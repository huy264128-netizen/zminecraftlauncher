#include "AppContext/AppContext.hpp"
#include <QStandardPaths>
#include <qdir.h>
#include <qstandardpaths.h>
#include <QSysInfo>
#include <qsysinfo.h>
AppContext::AppContext(){
    // 设置初始化的目录之类的东西
    launcherProfileDir=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    launcherConfig=launcherProfileDir.filePath("launcher.json");
    javaConfig=launcherProfileDir.filePath("java.json");
    dotMinecraftConfig=launcherProfileDir.filePath("dotMinecraft.json");
    osName=QSysInfo::prettyProductName();
    osType=QSysInfo::kernelType();
    osVersion=QSysInfo::kernelVersion();
    cpuArch=QSysInfo::currentCpuArchitecture();
    if(QFile::exists(launcherConfig)){
        readConfig();
    }else{
        requireInit=true;
    }
}
