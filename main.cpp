#include "mainwindow.h"
#include <QApplication>
#include "gamedata.h"

#include <QDateTime>
#include <QFile>
#include <QMutex>
#include <QTextStream>

#include <cstdio>

// 把 qDebug / qWarning 的输出同时写入 exe 同目录的 app.log，方便排查线上问题
static QMutex g_logMutex;
static QtMessageHandler g_previousHandler = nullptr;

static void fileMessageHandler(QtMsgType type,
                               const QMessageLogContext &context,
                               const QString &message)
{
    // 同时转发给默认处理器，Qt Creator 的 Application Output 才不会一片空白
    if (g_previousHandler) {
        g_previousHandler(type, context, message);
    } else {
        fprintf(stderr, "%s\n", qPrintable(message));
        fflush(stderr);
    }

    QMutexLocker locker(&g_logMutex);

    QFile file(QCoreApplication::applicationDirPath() + "/app.log");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    stream << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")
           << " | " << message << "\n";
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 关闭某个独立窗口时，不自动退出整个程序
    a.setQuitOnLastWindowClosed(false);

    g_previousHandler = qInstallMessageHandler(fileMessageHandler);

    // 加载游戏数据
    GameData::instance().loadAll();

    // 创建调度主窗口
    // MainWindow 构造函数中会自动显示标题页
    MainWindow w;

    return a.exec();
}
