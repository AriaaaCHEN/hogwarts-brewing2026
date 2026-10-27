#include "mainwindow.h"
#include <QStackedWidget>
#include <QPushButton>
#include <QKeyEvent>
#include <QMessageBox>
#include <QDebug> // 【新增】用于测试打印
#include "gamedata.h"

// 引入所有页面的头文件
#include "pages/titlepage.h"
#include "pages/sortingpage.h"
#include "pages/storypage.h"
#include "pages/brewingpage.h"
#include "pages/dialogpage.h"
#include "pages/introdialog.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // 1. 核心要求：固定窗口大小全屏展示
    // 全屏显示，但内部控件依然按 1280x720 坐标写
    showFullScreen();
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);

    // 2. 创建核心页面堆栈
    m_stack = new QStackedWidget(this);
    m_stack->setGeometry(0, 0, 1280, 720);
    setCentralWidget(m_stack);

    // 3. 实例化所有页面
    m_titlePage   = new TitlePage(this);
    m_sortingPage = new SortingPage(this);
    m_storyPage   = new StoryPage(this);
    m_brewingPage = new BrewingPage(this);
    m_dialogPage  = new DialogPage(this);

    m_stack->addWidget(m_titlePage);
    m_stack->addWidget(m_sortingPage);
    m_stack->addWidget(m_storyPage);
    m_stack->addWidget(m_brewingPage);
    m_stack->addWidget(m_dialogPage);

    // ==========================================
    // 4. 对接 P1 标题页的按钮信号
    // ==========================================

    // 开始游戏 -> 跳到分院页
    connect(m_titlePage, &TitlePage::startClicked, this, &MainWindow::showSorting);

    // 继续游戏 -> 调用 continueGame 恢复进度
    connect(m_titlePage, &TitlePage::continueClicked, this, &MainWindow::continueGame);

    // 游戏简介 -> 弹出简介对话框
    connect(m_titlePage, &TitlePage::introClicked, this, [this]() {
        IntroDialog dlg(this);
        dlg.exec();
    });

    // 退出 -> 关闭程序
    connect(m_titlePage, &TitlePage::exitClicked, this, &QWidget::close);

    // ==========================================
    // 5. 对接分院页 SortingPage 的信号
    // ==========================================
    connect(m_sortingPage, &SortingPage::finished, this, [this](const QString& house) {
        // 玩家选完学院后，把学院名存入存档
        GameData::instance().save().house = house;
        GameData::instance().saveToDisk();

        // 直接进入任务一（taskId=1）
        showBrewing(1);
    });

    // ==========================================
    // 6. 对接 B (BrewingPage) 的信号
    // ==========================================
    connect(m_brewingPage, &BrewingPage::taskFinished, this, [this](int taskId, int stars) {
        // 根据完成的任务 ID，跳到不同的剧情节点
        if (taskId == 0) {
            showStory("hagrid_end_tutorial"); // 教程做完，海格说话
        } else if (taskId == 1) {
            showStory("hermione_unlock");     // 任务一做完，赫敏撞你
        } else if (taskId == 2) {
            showStory("house_friend_unlock"); // 任务二做完，学院同学
        }

        // 存档推进
        GameData::instance().save().currentTask = taskId + 1;
        GameData::instance().saveToDisk();
    });

    // 【新增】接收 B 页面发出的 requestBack（用于弹窗中的退出熬制按钮）
    connect(m_brewingPage, &BrewingPage::requestBack, this, &MainWindow::showTitle);

    // 【新增】接收 B 页面的 potionBrewed 信号（修复 Bug #12，记录每瓶结果）
    connect(m_brewingPage, &BrewingPage::potionBrewed, this, [](const QString& recipeId, bool success) {
        qDebug() << "收到魔药台信号 - 药水:" << recipeId << " 是否成功:" << success;
    });

    // 【已删除】之前旧的切页信号，因为 B 已经改成弹窗 QDialog，如果保留会导致编译报错
    // connect(m_brewingPage, &BrewingPage::navMenuClicked, this, &MainWindow::showTitle);
    // connect(m_brewingPage, &BrewingPage::navTaskClicked, this, [this]() { showStory("task_menu_placeholder"); });
    // connect(m_brewingPage, &BrewingPage::navDialogClicked, this, [this]() { showDialog("hermione"); });

    // 7. 默认显示标题页
    showTitle();
}

MainWindow::~MainWindow() {}

// ==========================================
// 8. 页面切换接口实现
// ==========================================
void MainWindow::showTitle() {
    // 每次切回标题页，都重新检查一下是否有存档，决定按钮灰不灰
    m_titlePage->refreshContinueState();
    m_stack->setCurrentWidget(m_titlePage);
}

void MainWindow::showSorting() {
    m_sortingPage->resetQuiz(); // 每次进入分院页前，重置答题状态
    m_stack->setCurrentWidget(m_sortingPage);
}

void MainWindow::showStory(const QString& nodeId) {
    m_storyPage->setNode(nodeId); // 把参数传进去
    m_stack->setCurrentWidget(m_storyPage);
}

void MainWindow::showBrewing(int taskId) {
    m_brewingPage->setupTask(taskId);
    m_stack->setCurrentWidget(m_brewingPage);
}

void MainWindow::showDialog(const QString& charId) {
    m_dialogPage->setCharacter(charId); // 把参数传进去
    m_stack->setCurrentWidget(m_dialogPage);
}

void MainWindow::continueGame() {
    // 1. 从本地读档
    if (GameData::instance().loadFromDisk()) {
        int task = GameData::instance().save().currentTask;
        QString house = GameData::instance().save().house;

        qDebug() << "成功读取存档，学院:" << house << " 当前任务:" << task;

        // 2. 根据进度跳到对应页面
        if (task == 0) {
            // 教程还没做完，直接进操作台教程（taskId = 0）
            showBrewing(0);
        } else if (task == 1 || task == 2) {
            // 已经在做任务一或任务二了，跳到操作台（taskId = 1 或 2）
            showBrewing(task);
        } else {
            // 结局（task == 3），跳剧情
            showStory("ending");
        }
    } else {
        // 极少数情况（文件损坏），当没存档处理，重新开始
        showSorting();
    }
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        // 如果当前不在标题页，按 ESC 回标题页；如果在标题页，按 ESC 退出游戏
        if (m_stack->currentWidget() == m_titlePage) {
            int ret = QMessageBox::question(this, "退出", "确定要退出游戏吗？",
                                            QMessageBox::Yes | QMessageBox::No);
            if (ret == QMessageBox::Yes) {
                close();
            }
        } else {
            showTitle(); // 从其他页面按 ESC 退回到标题页
        }
    }
    QMainWindow::keyPressEvent(event);
}