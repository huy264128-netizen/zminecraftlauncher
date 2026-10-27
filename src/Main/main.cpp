#include "AppContext/AppContext.hpp"
#include "Gui/MainWindow.hpp"
#include "Gui/TabManager.hpp"
#include <QCoreApplication>
#include <qapplication.h>
#include <qcoreapplication.h>
#include <qlabel.h>
int main(int argc,char* argv[]){
    QApplication app(argc,argv);
    QCoreApplication::setApplicationName("ZMinecraftLauncher");
    AppContext context;
    // 当前先注册两个占位页面，验证标签栏与页面容器的切换。
    TabManager tabManager;
    auto testPage=new QLabel("Test Page");
    auto testPage2=new QLabel("Test Page 2");
    tabManager.createTab("Test Page", testPage);
    tabManager.createTab("Test Page 2", testPage2);
    MainWindow mainWindow(tabManager);
    mainWindow.show();
    return app.exec();
}
