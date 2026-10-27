#pragma once
#include "Gui/TopBar.hpp"
#include <QBoxLayout>
#include <QChar>
#include <QList>
#include <QStackedLayout>
#include <QWidget>
// 保存标签标题和页面的对应关系，并将它们安装到顶部栏及页面容器。
// 页面指针最初由调用者提供，安装到容器后交由 Qt 父子对象关系管理。
class TabManager {
  QList<QString> tabTitles;

public:
  QList<QWidget *> tabContents;
  // 按注册顺序分配标签索引；content 不能为空。
  void createTab(QString title, QWidget *widgetHandle);
  // 根据已注册标题生成 QTabBar，并将点击事件转发为页面切换信号。
  void setupTopBar(QHBoxLayout *layout, TopBar *topbar);
  // 将已注册页面放入同一个堆叠布局，索引与顶部标签一致。
  void setupPageContainer(QWidget *pageContainer, QStackedLayout *pageLayout);
};
