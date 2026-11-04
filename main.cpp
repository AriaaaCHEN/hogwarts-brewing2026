
#include "mainwindow.h"
#include <QApplication>
#include "gamedata.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 关闭某个独立窗口时，不自动退出整个程序
    a.setQuitOnLastWindowClosed(false);

    // 加载游戏数据
    GameData::instance().loadAll();

    // 创建调度主窗口
    // MainWindow 构造函数中会自动显示标题页
    MainWindow w;

    return a.exec();
}
