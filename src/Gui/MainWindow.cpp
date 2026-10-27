#include "Gui/MainWindow.hpp"
#include "Gui/TabManager.hpp"
#include "Gui/TopBar.hpp"
#include <QBoxLayout>
#include <QWidget>
#include <qnamespace.h>
#include <qstackedlayout.h>
#include <qwidget.h>
MainWindow::MainWindow(TabManager &tabManager, QWidget *parent) {
  // 自定义标题栏需要无边框窗口；页面区域占用剩余高度。
  setFixedSize(1200, 800);
  setWindowFlags(Qt::Window|Qt::FramelessWindowHint);
  auto layout = new QVBoxLayout(this);
  auto topBar = new TopBar(tabManager, this);
  auto pageContainer = new QWidget(this);
  auto pageContainerLayout = new QStackedLayout(pageContainer);
  layout->addWidget(topBar);
  layout->addWidget(pageContainer, 1);
  tabManager.setupPageContainer(pageContainer, pageContainerLayout);
  // 顶部标签索引与 tabContents 的注册顺序保持一致。
  connect(topBar, &TopBar::switchPage, this,
          [pageContainerLayout, &tabManager](int tabId) {
            pageContainerLayout->setCurrentWidget(
                tabManager.tabContents[tabId]);
          });
}
