#include "mainwindow.h"
#include <QStackedWidget>
#include <QPushButton>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QMessageBox>
#include <QDebug>
#include "gamedata.h"

#include "pages/titlepage.h"
#include "pages/sortingpage.h"
#include "pages/sortinghatpage.h"
#include "pages/storypage.h"
#include "pages/brewingpage.h"
#include "pages/dialogpage.h"
#include "pages/introdialog.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    showFullScreen();
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);

    // 1. 创建固定 1280x720 的居中外层容器（修复全屏左偏问题）
    m_centralWidget = new QWidget(this);
    m_centralWidget->setFixedSize(1280, 720);
    setCentralWidget(m_centralWidget); // QMainWindow 会接管它

    // 2. 创建核心页面堆栈，填满容器
    m_stack = new QStackedWidget(m_centralWidget);
    m_stack->setGeometry(0, 0, 1280, 720);

    // 3. 实例化所有页面
    m_titlePage     = new TitlePage(m_stack);
    m_sortingHatPage= new SortingHatPage(m_stack);
    m_sortingPage   = new SortingPage(m_stack);
    m_storyPage     = new StoryPage(m_stack);
    m_brewingPage   = new BrewingPage(m_stack);
    m_dialogPage    = new DialogPage(m_stack);

    // 加入页面堆栈
    m_stack->addWidget(m_titlePage);
    m_stack->addWidget(m_sortingHatPage);
    m_stack->addWidget(m_sortingPage);
    m_stack->addWidget(m_storyPage);
    m_stack->addWidget(m_brewingPage);
    m_stack->addWidget(m_dialogPage);

    // 4. 对接 P1 标题页
    connect(m_titlePage, &TitlePage::startClicked, this, [this]() {
        m_stack->setCurrentWidget(m_sortingHatPage);
    });
    connect(m_titlePage, &TitlePage::continueClicked, this, &MainWindow::continueGame);
    connect(m_titlePage, &TitlePage::introClicked, this, [this]() {
        IntroDialog dlg(this);
        dlg.exec();
    });
    connect(m_titlePage, &TitlePage::exitClicked, this, &QWidget::close);

    // 5. 对接分院帽前置页
    connect(m_sortingHatPage, &SortingHatPage::introFinished, this, &MainWindow::showSorting);

    // 6. 对接分院答题页
    connect(m_sortingPage, &SortingPage::finished, this, [this](const QString& house) {
        GameData::instance().save().house = house;
        GameData::instance().saveToDisk();

        // 【修复 Bug #1】文档要求：新游戏分院结束后，先进海格教程 (taskId=0)
        showBrewing(0);
    });

    // 7. 对接 B (BrewingPage)
    connect(m_brewingPage, &BrewingPage::taskFinished, this, [this](int taskId, int stars) {
        if (taskId == 0) {
            showStory("hagrid_end_tutorial");
        } else if (taskId == 1) {
            showStory("hermione_unlock");
        } else if (taskId == 2) {
            showStory("house_friend_unlock");
        }

        GameData::instance().save().currentTask = taskId + 1;
        GameData::instance().saveToDisk();
    });

    connect(m_brewingPage, &BrewingPage::requestBack, this, &MainWindow::showTitle);
    connect(m_brewingPage, &BrewingPage::potionBrewed, this, [](const QString& recipeId, bool success) {
        qDebug() << "收到魔药台信号 - 药水:" << recipeId << " 是否成功:" << success;
    });

    showTitle();
}

MainWindow::~MainWindow() {}

// ================= 页面切换接口实现 =================

void MainWindow::showTitle() {
    // 切页前暂停制作
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    m_titlePage->refreshContinueState();
    m_stack->setCurrentWidget(m_titlePage);
}

void MainWindow::showSorting() {
    m_sortingPage->resetQuiz();
    m_stack->setCurrentWidget(m_sortingPage);
}

void MainWindow::showStory(const QString& nodeId) {
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    m_storyPage->setNode(nodeId);
    m_stack->setCurrentWidget(m_storyPage);
}

void MainWindow::showBrewing(int taskId) {
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    m_brewingPage->setupTask(taskId);
    m_stack->setCurrentWidget(m_brewingPage);
}

void MainWindow::showDialog(const QString& charId) {
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    m_dialogPage->setCharacter(charId);
    m_stack->setCurrentWidget(m_dialogPage);
}

void MainWindow::continueGame() {
    if (GameData::instance().loadFromDisk()) {
        int task = GameData::instance().save().currentTask;
        if (task == 0) {
            showBrewing(0);
        } else if (task == 1 || task == 2) {
            showBrewing(task);
        } else {
            showStory("ending");
        }
    } else {
        showSorting();
    }
}

// ================= 居中与按键 =================

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    // 让 1280x720 的容器在屏幕绝对居中
    if (m_centralWidget) {
        int x = (width() - 1280) / 2;
        int y = (height() - 720) / 2;
        m_centralWidget->move(x, y);
    }
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        if (m_stack->currentWidget() == m_titlePage) {
            int ret = QMessageBox::question(this, "退出", "确定要退出游戏吗？",
                                            QMessageBox::Yes | QMessageBox::No);
            if (ret == QMessageBox::Yes) {
                close();
            }
        } else {
            showTitle();
        }
    }
    QMainWindow::keyPressEvent(event);
}