#include "Gui/TabManager.hpp"
#include "Gui/TopBar.hpp"
#include <QButtonGroup>
#include <QPushButton>
#include <QString>
#include <QWidget>
#include <qfuture.h>
#include <qpushbutton.h>
#include <qtabbar.h>
#include <qtabwidget.h>
void TabManager::createTab(QString title, QWidget *content) {
  // 标题与页面同步追加，二者的相同索引用于切换页面。
  tabTitles.append(title);
  assert(content!=nullptr);
  tabContents.append(content);
}
void TabManager::setupTopBar(QHBoxLayout *layout, TopBar *topbar) {
  int tabId = 0;
  auto tabBar=new QTabBar(topbar);
  for (auto title : tabTitles) {
      tabBar->addTab(title);
  }
  tabBar->setFixedHeight(48);
  layout->addWidget(tabBar);
  // QTabBar 的点击索引直接对应堆叠布局中的页面顺序。
  topbar->connect(tabBar, &QTabBar::tabBarClicked, topbar,&TopBar::switchPage);
}
void TabManager::setupPageContainer(QWidget *pageContainer, QStackedLayout *pageLayout){
    // 设置父对象后，页面的生命周期由 pageContainer 管理。
    for(auto pageContent:tabContents){
        pageContent->setParent(pageContainer);
        pageLayout->addWidget(pageContent);
    }
}
