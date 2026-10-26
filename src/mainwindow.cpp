#include "mainwindow.h"
#include <QStackedWidget>
#include <QPushButton>
#include "gamedata.h"

// 引入所有页面的头文件
#include "pages/titlepage.h"
#include "pages/sortingpage.h"
#include "pages/storypage.h"
#include "pages/brewingpage.h"
#include "pages/dialogpage.h"
#include "pages/introdialog.h" 

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // 1. 核心要求：固定窗口大小 1280x720，去掉最大化按钮
    setFixedSize(1280, 720);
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
    
    // 继续游戏 -> 暂时先跳到操作台
    connect(m_titlePage, &TitlePage::continueClicked, this, [this]() {
        showBrewing(1); 
    });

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
        showStory("hermione_unlock"); 
    });

    connect(m_brewingPage, &BrewingPage::navMenuClicked, this, &MainWindow::showTitle);
    connect(m_brewingPage, &BrewingPage::navTaskClicked, this, [this]() {
        showStory("task_menu_placeholder"); 
    });
    connect(m_brewingPage, &BrewingPage::navDialogClicked, this, [this]() {
        showDialog("hermione");
    });

    // 7. 默认显示标题页
    showTitle();
}

MainWindow::~MainWindow() {}

// ==========================================
// 8. 页面切换接口实现
// ==========================================
void MainWindow::showTitle()   { m_stack->setCurrentWidget(m_titlePage); }
void MainWindow::showSorting() { m_stack->setCurrentWidget(m_sortingPage); }

void MainWindow::showStory(const QString& nodeId) { 
    m_stack->setCurrentWidget(m_storyPage); 
}

void MainWindow::showBrewing(int taskId) { 
    m_brewingPage->setupTask(taskId); 
    m_stack->setCurrentWidget(m_brewingPage); 
}

void MainWindow::showDialog(const QString& charId) { 
    m_stack->setCurrentWidget(m_dialogPage); 
}