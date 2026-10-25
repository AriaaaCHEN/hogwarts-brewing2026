#include "mainwindow.h"
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>

// 引入所有页面的头文件（等会儿建好的空壳）
#include "pages/titlepage.h"
#include "pages/sortingpage.h"
#include "pages/storypage.h"
#include "pages/brewingpage.h"
#include "pages/dialogpage.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // 1. 核心要求：固定窗口大小 1280x720，去掉最大化按钮
    setFixedSize(1280, 720);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);

    // 2. 创建核心页面堆栈
    m_stack = new QStackedWidget(this);
    m_stack->setGeometry(0, 0, 1280, 720); // 占满整个客户区
    setCentralWidget(m_stack);

    // 3. 实例化 5 个页面（IntroDialog 是弹窗，不需要放进来）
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

    // 4. 先让 TitlePage 假装有个按钮，方便你测试切页
    // （这部分我们周四会按新任务单重写，现在先用它验证切页）
    QPushButton *testBtn = new QPushButton("点我测试跳到分院页", m_titlePage);
    testBtn->setGeometry(540, 600, 200, 50); // 绝对坐标居中
    
    // 连接按钮信号，跳转到分院页
    connect(testBtn, &QPushButton::clicked, this, &MainWindow::showSorting);

    // 5. 默认显示标题页
    showTitle();
}

MainWindow::~MainWindow() {}

// ====== 实现页面切换接口 ======
void MainWindow::showTitle()   { m_stack->setCurrentWidget(m_titlePage); }
void MainWindow::showSorting() { m_stack->setCurrentWidget(m_sortingPage); }
void MainWindow::showStory(const QString&)   { m_stack->setCurrentWidget(m_storyPage); }
void MainWindow::showBrewing(int)            { m_stack->setCurrentWidget(m_brewingPage); }
void MainWindow::showDialog(const QString&)  { m_stack->setCurrentWidget(m_dialogPage); }