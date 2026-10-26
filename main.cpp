#include <QApplication>
#include "src/mainwindow.h"
#include "src/gamedata.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 启动时先读一遍数据
    GameData::instance().loadAll(); 

    MainWindow w;
    w.show();
    return app.exec();
}