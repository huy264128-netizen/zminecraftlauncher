#pragma once
#include <qtmetamacros.h>
#include <qwidget.h>
class TabManager;
// 自定义无边框标题栏：显示标签、最小化与关闭按钮，并支持拖动窗口。
class TopBar : public QWidget {
  Q_OBJECT
public:
  explicit TopBar(TabManager &tabManager, QWidget *parent = nullptr);

protected:
  // 左键按下时请求系统开始移动顶层窗口。
  void mousePressEvent(QMouseEvent *event) override;
signals:
  // 参数是被点击标签的索引。
  void switchPage(int);
};
