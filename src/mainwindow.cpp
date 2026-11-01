#include "mainwindow.h"
#include <QStackedWidget>
#include <QPushButton>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QMessageBox>
#include <QDebug>
#include <QTimer>
#include "gamedata.h"

#include "pages/titlepage.h"
#include "pages/sortingpage.h"
#include "pages/sortinghatpage.h"
#include "pages/storypage.h"
#include "pages/brewingpage.h"
#include "pages/dialogpage.h"
#include "pages/introdialog.h"
#include "pages/chatlistpage.h"
#include "pages/chatdialog.h"
#include "pages/menudialog.h"
#include "pages/taskdialog.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    showFullScreen();
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);

    // 1. 创建固定 1280x720 的居中外层容器
    m_centralWidget = new QWidget(this);
    m_centralWidget->setFixedSize(1280, 720);
    setCentralWidget(m_centralWidget);

    // 2. 创建核心页面堆栈，填满容器
    m_stack = new QStackedWidget(m_centralWidget);
    m_stack->setGeometry(0, 0, 1280, 720);

    // 3. 实例化所有页面
    m_titlePage      = new TitlePage(m_stack);
    m_sortingHatPage = new SortingHatPage(m_stack);
    m_sortingPage    = new SortingPage(m_stack);
    m_storyPage      = new StoryPage(m_stack);
    m_brewingPage    = new BrewingPage(m_stack);
    m_dialogPage     = new DialogPage(m_stack);

    // 实例化弹窗（独立系统窗口）
    m_chatListPage = new ChatListPage(this);
    m_chatDialog = new ChatDialog(this);
    m_menuDialog = new MenuDialog(this);
    m_taskDialog = new TaskDialog(this);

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
        showBrewing(0);
    });

    // 7. 对接 B (BrewingPage) 任务完成逻辑
    connect(m_brewingPage, &BrewingPage::taskFinished, this, [this](int taskId, int stars) {
        Q_UNUSED(stars);
        if (taskId == 0) showStory("hagrid_end_tutorial");
        else if (taskId == 1) showStory("hermione_unlock");
        else if (taskId == 2) showStory("house_friend_unlock");

        GameData::instance().save().currentTask = taskId + 1;
        GameData::instance().saveToDisk();
    });

    // ==========================================
    // 8. 聊天列表和聊天详情
    // ==========================================
    connect(m_brewingPage, &BrewingPage::navDialogClicked, this, [this]() {
        QPoint dialogPos = mapToGlobal(rect().center() - m_chatListPage->rect().center());
        m_chatListPage->move(dialogPos);
        m_chatListPage->exec();
    });

    connect(m_chatListPage, &ChatListPage::requestBack, this, [this]() {
        m_chatListPage->accept();
    });

    connect(m_chatListPage, &ChatListPage::characterSelected, this, [this](const QString& charId) {
        Q_UNUSED(charId);
        m_chatListPage->hide();
        QPoint dialogPos = mapToGlobal(rect().center() - m_chatDialog->rect().center());
        m_chatDialog->move(dialogPos);
        m_chatDialog->exec();
        m_chatListPage->show();
    });

    connect(m_chatDialog, &ChatDialog::requestBack, this, [this]() {
        m_chatDialog->accept();
    });

    connect(m_chatDialog, &ChatDialog::sendMessage, this, [this](const QString& text) {
        m_chatDialog->appendMessage("我", text);
        QTimer::singleShot(1000, this, [this]() {
            m_chatDialog->appendMessage("赫敏", "我刚才去查了一下《霍格沃茨：一段校史》，你说的这个情况确实很奇妙！");
        });
    });

    // ==========================================
    // 9. 接入菜单弹窗
    // ==========================================
    connect(m_brewingPage, &BrewingPage::navMenuClicked, this, [this]() {
        QPoint dialogPos = mapToGlobal(rect().center() - m_menuDialog->rect().center());
        m_menuDialog->move(dialogPos);
        m_menuDialog->exec();
    });

    connect(m_menuDialog, &MenuDialog::resumeClicked, m_menuDialog, &MenuDialog::accept);
    connect(m_menuDialog, &MenuDialog::saveClicked, this, []() {
        GameData::instance().saveToDisk();
        qDebug() << "游戏已手动保存！";
    });
    connect(m_menuDialog, &MenuDialog::exitClicked, this, &QWidget::close);

    // ==========================================
    // 10. 接入任务弹窗
    // ==========================================
    connect(m_brewingPage, &BrewingPage::navTaskClicked, this, [this]() {
        int currentTask = GameData::instance().save().currentTask;
        m_taskDialog->updateTaskInfo(currentTask);

        QPoint dialogPos = mapToGlobal(rect().center() - m_taskDialog->rect().center());
        m_taskDialog->move(dialogPos);
        m_taskDialog->exec();
    });

    connect(m_taskDialog, &TaskDialog::resumeClicked, m_taskDialog, &TaskDialog::accept);

    // 11. 其他信号
    connect(m_brewingPage, &BrewingPage::requestBack, this, &MainWindow::showTitle);
    connect(m_brewingPage, &BrewingPage::potionBrewed, this, [](const QString& recipeId, bool success) {
        qDebug() << "收到魔药台信号 - 药水:" << recipeId << " 是否成功:" << success;
    });

    showTitle();
}

MainWindow::~MainWindow() {}

void MainWindow::showTitle() {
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
        if (task == 0) showBrewing(0);
        else if (task == 1 || task == 2) showBrewing(task);
        else showStory("ending");
    } else {
        showSorting();
    }
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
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
            if (ret == QMessageBox::Yes) close();
        } else {
            showTitle();
        }
    }
    QMainWindow::keyPressEvent(event);
}