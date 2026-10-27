#include "Gui/TopBar.hpp"
#include "Gui/TabManager.hpp"
#include <QBoxLayout>
#include <QPushButton>
#include <QWidget>
#include <qapplication.h>
#include <qnamespace.h>
#include <qstyle.h>
#include <qtoolbutton.h>
#include <qwidget.h>
#include <QWindow>
#include <QMouseEvent>
TopBar::TopBar(TabManager& tabManager,QWidget* parent):QWidget(parent){
    auto layout= new QHBoxLayout(this);
    setFixedHeight(48);
    tabManager.setupTopBar(layout, this);
    // 弹性空白将窗口控制按钮推到标题栏右侧。
    layout->addStretch();
    auto * minButton= new QToolButton(this);
    auto * closeButton= new QToolButton(this);
    auto *style=QApplication::style();
    minButton->setIcon(style->standardIcon(QStyle::SP_TitleBarMinButton));
    closeButton->setIcon(style->standardIcon(QStyle::SP_TitleBarCloseButton));
    minButton->setFixedWidth(32);
    closeButton->setFixedWidth(32);
    layout->addWidget(minButton);
    layout->addWidget(closeButton);
    connect(minButton,&QToolButton::clicked,window(),&QWidget::showMinimized);
    connect(closeButton,&QToolButton::clicked,window(),&QWidget::close);
}
void TopBar::mousePressEvent(QMouseEvent *event){
    if(event->button()==Qt::LeftButton){
        // 由窗口系统处理移动，适配无边框窗口的拖动行为。
        if(auto * handle=window()->windowHandle()){
            handle->startSystemMove();
        }
    }
}
