
#include "mainwindow.h"

#include <QApplication>
#include <QPushButton>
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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // MainWindow 只负责调度，不显示主窗口
    hide();

    // ==========================================
    // 1. 创建六个独立游戏页面
    // ==========================================

    m_titlePage = new TitlePage(nullptr);
    m_sortingPage = new SortingPage(nullptr);
    m_sortingHatPage = new SortingHatPage(nullptr);
    m_storyPage = new StoryPage(nullptr);
    m_brewingPage = new BrewingPage(nullptr);
    m_dialogPage = new DialogPage(nullptr);

    // 设置独立窗口标题和大小
    m_titlePage->setWindowTitle("霍格沃茨：魔药试炼");
    m_titlePage->setFixedSize(1280, 720);

    m_sortingPage->setWindowTitle("分院仪式");
    m_sortingPage->setFixedSize(1280, 720);

    m_sortingHatPage->setWindowTitle("分院帽");
    m_sortingHatPage->setFixedSize(1280, 720);

    m_storyPage->setWindowTitle("剧情");
    m_storyPage->setFixedSize(1280, 720);

    m_brewingPage->setWindowTitle("魔药试炼");
    m_brewingPage->setFixedSize(1280, 720);

    m_dialogPage->setWindowTitle("角色对话");
    m_dialogPage->setFixedSize(1280, 720);

    // ==========================================
    // 2. 创建弹窗
    // ==========================================

    m_chatListPage = new ChatListPage(this);
    m_chatDialog = new ChatDialog(this);
    m_menuDialog = new MenuDialog(this);
    m_taskDialog = new TaskDialog(this);

    // ==========================================
    // 3. 对接标题页
    // ==========================================

    // 开始游戏：先进入分院帽前置页
    connect(m_titlePage, &TitlePage::startClicked,
            this, [this]() {
                hideAllPages();
                m_sortingHatPage->show();
            });

    connect(m_titlePage, &TitlePage::continueClicked,
            this, &MainWindow::continueGame);

    connect(m_titlePage, &TitlePage::introClicked,
            this, [this]() {
                IntroDialog dlg(m_titlePage);
                dlg.exec();
            });

    connect(m_titlePage, &TitlePage::exitClicked,
            this, []() {
                QApplication::quit();
            });

    // ==========================================
    // 4. 对接分院帽前置页
    // ==========================================

    connect(m_sortingHatPage, &SortingHatPage::introFinished,
            this, &MainWindow::showSorting);

    // ==========================================
    // 5. 对接分院答题页
    // ==========================================

    connect(m_sortingPage, &SortingPage::finished,
            this, [this](const QString& house) {
                GameData::instance().save().house = house;
                GameData::instance().saveToDisk();

                showBrewing(0);
            });

    // ==========================================
    // 6. 对接魔药台任务完成逻辑
    // ==========================================

    connect(m_brewingPage, &BrewingPage::taskFinished,
            this, [this](int taskId, int stars) {
                Q_UNUSED(stars);

                if (taskId == 0)
                    showStory("hagrid_end_tutorial");
                else if (taskId == 1)
                    showStory("hermione_unlock");
                else if (taskId == 2)
                    showStory("house_friend_unlock");

                GameData::instance().save().currentTask = taskId + 1;
                GameData::instance().saveToDisk();
            });

    // ==========================================
    // 7. 聊天列表和聊天详情
    // ==========================================

    // 打开聊天列表
    connect(m_brewingPage, &BrewingPage::navDialogClicked,
            this, [this]() {
                QPoint dialogPos =
                    m_brewingPage->geometry().center()
                    - m_chatListPage->rect().center();

                m_chatListPage->move(dialogPos);
                m_chatListPage->open();
            });

    // 聊天列表内部返回按钮
    connect(m_chatListPage, &ChatListPage::requestBack,
            this, [this]() {
                m_chatListPage->accept();
            });

    // 选择角色后隐藏列表，打开聊天详情
    connect(m_chatListPage, &ChatListPage::characterSelected,
            this, [this](const QString& charId) {
                Q_UNUSED(charId);

                m_chatListPage->hide();

                QPoint dialogPos =
                    m_brewingPage->geometry().center()
                    - m_chatDialog->rect().center();

                m_chatDialog->move(dialogPos);
                m_chatDialog->open();
            });

    // 聊天详情关闭后重新显示聊天列表
    connect(m_chatDialog, &QDialog::finished,
            this, [this](int result) {
                Q_UNUSED(result);

                m_chatListPage->open();
            });

    // 聊天详情内部返回按钮
    connect(m_chatDialog, &ChatDialog::requestBack,
            this, [this]() {
                m_chatDialog->accept();
            });

    // 聊天消息发送
    connect(m_chatDialog, &ChatDialog::sendMessage,
            this, [this](const QString& text) {
                m_chatDialog->appendMessage("我", text);

                QTimer::singleShot(1000, this, [this]() {
                    m_chatDialog->appendMessage(
                        "赫敏",
                        "我刚才去查了一下《霍格沃茨：一段校史》，你说的这个情况确实很奇妙！"
                        );
                });
            });

    // ==========================================
    // 8. 接入菜单弹窗
    // ==========================================

    connect(m_brewingPage, &BrewingPage::navMenuClicked,
            this, [this]() {
                QPoint dialogPos =
                    m_brewingPage->geometry().center()
                    - m_menuDialog->rect().center();

                m_menuDialog->move(dialogPos);
                m_menuDialog->exec();
            });

    connect(m_menuDialog, &MenuDialog::resumeClicked,
            m_menuDialog, &MenuDialog::accept);

    connect(m_menuDialog, &MenuDialog::saveClicked,
            this, []() {
                GameData::instance().saveToDisk();
                qDebug() << "游戏已手动保存！";
            });

    connect(m_menuDialog, &MenuDialog::exitClicked,
            this, []() {
                QApplication::quit();
            });

    // ==========================================
    // 9. 接入任务弹窗
    // ==========================================

    connect(m_brewingPage, &BrewingPage::navTaskClicked,
            this, [this]() {
                int currentTask = GameData::instance().save().currentTask;

                m_taskDialog->updateTaskInfo(currentTask);

                QPoint dialogPos =
                    m_brewingPage->geometry().center()
                    - m_taskDialog->rect().center();

                m_taskDialog->move(dialogPos);
                m_taskDialog->exec();
            });

    connect(m_taskDialog, &TaskDialog::resumeClicked,
            m_taskDialog, &TaskDialog::accept);

    // ==========================================
    // 10. 其他信号
    // ==========================================

    connect(m_brewingPage, &BrewingPage::requestBack,
            this, &MainWindow::showTitle);

    connect(m_brewingPage, &BrewingPage::potionBrewed,
            this, [](const QString& recipeId, bool success) {
                qDebug() << "收到魔药台信号 - 药水:"
                         << recipeId
                         << " 是否成功:"
                         << success;
            });

    // ==========================================
    // 11. 显示第一个页面
    // ==========================================

    showTitle();
}

MainWindow::~MainWindow()
{
    // 独立页面使用 nullptr 创建，需要手动释放
    delete m_titlePage;
    delete m_sortingPage;
    delete m_sortingHatPage;
    delete m_storyPage;
    delete m_brewingPage;
    delete m_dialogPage;
}

// ==========================================
// 隐藏所有游戏页面
// ==========================================

void MainWindow::hideAllPages()
{
    m_titlePage->hide();
    m_sortingPage->hide();
    m_sortingHatPage->hide();
    m_storyPage->hide();
    m_brewingPage->hide();
    m_dialogPage->hide();
}

// ==========================================
// 显示标题页
// ==========================================

void MainWindow::showTitle()
{
    if (m_brewingPage)
        m_brewingPage->pauseBrewing();

    hideAllPages();

    m_titlePage->refreshContinueState();
    m_titlePage->show();
}

// ==========================================
// 显示分院答题页
// ==========================================

void MainWindow::showSorting()
{
    hideAllPages();

    m_sortingPage->resetQuiz();
    m_sortingPage->show();
}

// ==========================================
// 显示剧情页
// ==========================================

void MainWindow::showStory(const QString& nodeId)
{
    if (m_brewingPage)
        m_brewingPage->pauseBrewing();

    hideAllPages();

    m_storyPage->setNode(nodeId);
    m_storyPage->show();
}

// ==========================================
// 显示魔药台
// ==========================================

void MainWindow::showBrewing(int taskId)
{
    if (m_brewingPage)
        m_brewingPage->pauseBrewing();

    hideAllPages();

    m_brewingPage->setupTask(taskId);
    m_brewingPage->show();
}

// ==========================================
// 显示角色对话页
// ==========================================

void MainWindow::showDialog(const QString& charId)
{
    if (m_brewingPage)
        m_brewingPage->pauseBrewing();

    hideAllPages();

    m_dialogPage->setCharacter(charId);
    m_dialogPage->show();
}

// ==========================================
// 继续游戏
// ==========================================

void MainWindow::continueGame()
{
    if (GameData::instance().loadFromDisk()) {
        int task = GameData::instance().save().currentTask;

        if (task == 0)
            showBrewing(0);
        else if (task == 1 || task == 2)
            showBrewing(task);
        else
            showStory("ending");
    }
    else {
        showSorting();
    }
}
