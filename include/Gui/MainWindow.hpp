#pragma once
#include <QtWidgets>
#include <QBoxLayout>
class TabManager;
// 无边框主窗口：组合顶部栏与可切换的页面容器。
class MainWindow : public QWidget {
public:
  // tabManager 在窗口存活期间必须保持有效。
  explicit MainWindow(TabManager& tabManager,QWidget *parent = nullptr);
};
