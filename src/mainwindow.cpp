#include "mainwindow.h"
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>

#include "pages/titlepage.h"
#include "pages/sortingpage.h"
#include "pages/storypage.h"
#include "pages/brewingpage.h"
#include "pages/dialogpage.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setFixedSize(1280, 720);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);

    m_stack = new QStackedWidget(this);
    m_stack->setGeometry(0, 0, 1280, 720);
    setCentralWidget(m_stack);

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

    QPushButton *testBtn = new QPushButton("点我测试跳到操作台", m_titlePage);
    testBtn->setGeometry(540, 600, 200, 50);
    connect(testBtn, &QPushButton::clicked, this, [this]() { showBrewing(1); });

    // 接 B 的信号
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

    showTitle();
}

MainWindow::~MainWindow() {}

void MainWindow::showTitle()   { m_stack->setCurrentWidget(m_titlePage); }
void MainWindow::showSorting() { m_stack->setCurrentWidget(m_sortingPage); }
void MainWindow::showStory(const QString& nodeId) { m_stack->setCurrentWidget(m_storyPage); }
void MainWindow::showBrewing(int taskId) { 
    m_brewingPage->setupTask(taskId); 
    m_stack->setCurrentWidget(m_brewingPage); 
}
void MainWindow::showDialog(const QString& charId) { m_stack->setCurrentWidget(m_dialogPage); }