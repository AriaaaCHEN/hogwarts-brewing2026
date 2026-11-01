#include "mainwindow.h"
#include <QApplication>
#include "gamedata.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // 【关键】防止关闭弹窗时整个游戏退出
    a.setQuitOnLastWindowClosed(false);

    GameData::instance().loadAll();
    MainWindow w;
    w.show();
    return a.exec();
}