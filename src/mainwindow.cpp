#include "mainwindow.h"

#include <QApplication>
#include <QPushButton>
#include <QDebug>
#include <QTimer>
#include <QMessageBox>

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
    // 1. 创建六个独立游戏页面 (B的多窗口架构)
    // ==========================================
    m_titlePage = new TitlePage(nullptr);
    m_sortingPage = new SortingPage(nullptr);
    m_sortingHatPage = new SortingHatPage(nullptr);
    m_storyPage = new StoryPage(nullptr);
    m_brewingPage = new BrewingPage(nullptr);
    m_dialogPage = new DialogPage(nullptr);

    // 给所有独立页面安装拦截器，用来统一处理关闭逻辑
    m_titlePage->installEventFilter(this);
    m_sortingPage->installEventFilter(this);
    m_sortingHatPage->installEventFilter(this);
    m_storyPage->installEventFilter(this);
    m_brewingPage->installEventFilter(this);
    m_dialogPage->installEventFilter(this);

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
    connect(m_titlePage, &TitlePage::startClicked, this, [this]() {
        // 👇 开始新游戏，彻底重置旧存档（修复Bug #1）
        GameData::instance().resetSave();
        
        hideAllPages();
        m_sortingHatPage->show();
    });

    connect(m_titlePage, &TitlePage::continueClicked, this, &MainWindow::continueGame);

    connect(m_titlePage, &TitlePage::introClicked, this, [this]() {
        IntroDialog dlg(m_titlePage);
        dlg.exec();
    });

    connect(m_titlePage, &TitlePage::exitClicked, this, []() {
        QApplication::quit();
    });

    // ==========================================
    // 4. 对接分院帽前置页
    // ==========================================
    connect(m_sortingHatPage, &SortingHatPage::introFinished, this, &MainWindow::showSorting);

    // ==========================================
    // 5. 对接分院答题页
    // ==========================================
    connect(m_sortingPage, &SortingPage::finished, this, [this](const QString& house) {
        GameData::instance().save().house = house;
        GameData::instance().saveToDisk();
        // 不要直接进操作台，先播放海格的新手教程开场剧情！
        showStory("hagrid_intro_1");
    });

    // ==========================================
    // 6. 【核心融合】对接魔药台任务完成逻辑
    // ==========================================
    connect(m_brewingPage, &BrewingPage::taskFinished, this, [this](int taskId, int stars) {
        // 任务单要求：直接累加，0星也保留（修复Bug #2）
        GameData::instance().save().stars += stars;
        qDebug() << "任务" << taskId << "完成，获得星级:" << stars << " 当前总星级:" << GameData::instance().save().stars;

        // 剧情跳转与解锁逻辑
        if (taskId == 0) {
            showStory("hagrid_end_tutorial");
            GameData::instance().save().currentTask = 1;
            if (!GameData::instance().save().unlockedChars.contains("hagrid")) {
                GameData::instance().save().unlockedChars.append("hagrid");
            }
        } else if (taskId == 1) {
            showStory("hermione_unlock");
            GameData::instance().save().currentTask = 2;
            if (!GameData::instance().save().unlockedChars.contains("hermione")) {
                GameData::instance().save().unlockedChars.append("hermione");
            }
        } else if (taskId == 2) {
            showStory("house_friend_unlock");
            GameData::instance().save().currentTask = 3;
            // 👇 统一角色 ID（修复Bug #7）
            QString friendId = "house_friend"; 
            if (!GameData::instance().save().unlockedChars.contains(friendId)) {
                GameData::instance().save().unlockedChars.append(friendId);
            }
        }

        GameData::instance().saveToDisk();
    });

    // ==========================================
    // 7. 对接剧情页
    // ==========================================
    connect(m_storyPage, &StoryPage::continueClicked, this, [this]() {
        int task = GameData::instance().save().currentTask;
        // 处理新手教程的特殊情况
        // 因为刚分院完，currentTask 还是 0
        if (task == 0) {
            showBrewing(0); // 看完海格的 intro_1，进入操作台做第一瓶
        } else if (task == 1) {
            showBrewing(1);
        } else if (task == 2) {
            showBrewing(2);
        } else {
            showTitle();
        }
    });

    // ==========================================
    // 8. 聊天列表和聊天详情
    // ==========================================
    connect(m_brewingPage, &BrewingPage::navDialogClicked, this, [this]() {
        // 在打开列表前，刷新一次动态按钮
        m_chatListPage->refreshList();

        QPoint globalPos = m_brewingPage->mapToGlobal(m_brewingPage->rect().center());
        QPoint dialogPos = globalPos - m_chatListPage->rect().center();
        m_chatListPage->move(dialogPos);
        m_chatListPage->open();
    });

    connect(m_chatListPage, &ChatListPage::requestBack, this, [this]() {
        m_chatListPage->accept();
    });

    connect(m_chatListPage, &ChatListPage::characterSelected, this, [this](const QString& charId) {
        m_chatListPage->hide();

        // 解开注释：设置当前聊天角色
        m_chatDialog->setCharacter(charId);

        QPoint globalPos = m_brewingPage->mapToGlobal(m_brewingPage->rect().center());
        QPoint dialogPos = globalPos - m_chatDialog->rect().center();
        m_chatDialog->move(dialogPos);
        m_chatDialog->open();
    });

    connect(m_chatDialog, &QDialog::finished, this, [this](int result) {
        Q_UNUSED(result);
        m_chatListPage->open();
    });

    connect(m_chatDialog, &ChatDialog::requestBack, this, [this]() {
        m_chatDialog->accept();
    });

    connect(m_chatDialog, &ChatDialog::sendMessage, this, [this](const QString& text) {
        m_chatDialog->appendMessage("我", text);

        // 解开注释：记录当前聊天的角色 ID
        QString currentChatId = m_chatDialog->getCurrentCharId();

        QTimer::singleShot(1000, this, [this, currentChatId]() {
            // 防串台检查：如果窗口没关，且当前角色还是发送消息时的角色
            if (m_chatDialog->isVisible() && m_chatDialog->getCurrentCharId() == currentChatId) {
                QString replySender = "对方";
                QString replyText = "我听到了。";

                if (currentChatId == "hermione") {
                    replySender = "赫敏";
                    replyText = "我刚才去查了一下《霍格沃茨：一段校史》，你说的这个情况确实很奇妙！";
                } else if (currentChatId == "hagrid") {
                    replySender = "海格";
                    replyText = "哈哈，那可真不错！来块岩皮饼吗？";
                } else if (currentChatId == "house_friend") {
                    replySender = "学院伙伴";
                    replyText = "听起来很有趣，回头我们再一起去图书馆吧。";
                } else if (currentChatId == "harry") {
                    replySender = "哈利";
                    replyText = "确实，我们要不要去找罗恩商量一下？";
                } else if (currentChatId == "ron") {
                    replySender = "罗恩";
                    replyText = "梅林的胡子啊！这可太神奇了。";
                } else if (currentChatId == "draco") {
                    replySender = "德拉科";
                    replyText = "哼，这点小事也值得大惊小怪。";
                }

                m_chatDialog->appendMessage(replySender, replyText);
            }
        });
    });
    // ==========================================
    // 9. 接入菜单弹窗
    // ==========================================
    connect(m_brewingPage, &BrewingPage::navMenuClicked, this, [this]() {
        QPoint globalPos = m_brewingPage->mapToGlobal(m_brewingPage->rect().center());
        QPoint dialogPos = globalPos - m_menuDialog->rect().center();
        m_menuDialog->move(dialogPos);
        m_menuDialog->exec();
    });

    connect(m_menuDialog, &MenuDialog::resumeClicked, m_menuDialog, &MenuDialog::accept);
    connect(m_menuDialog, &MenuDialog::saveClicked, this, []() {
        GameData::instance().saveToDisk();
        qDebug() << "游戏已手动保存！";
    });
    connect(m_menuDialog, &MenuDialog::exitClicked, this, []() {
        QApplication::quit();
    });

    // ==========================================
    // 10. 接入任务弹窗
    // ==========================================
    connect(m_brewingPage, &BrewingPage::navTaskClicked, this, [this]() {
        int currentTask = GameData::instance().save().currentTask;
        m_taskDialog->updateTaskInfo(currentTask);
        QPoint globalPos = m_brewingPage->mapToGlobal(m_brewingPage->rect().center());
        QPoint dialogPos = globalPos - m_taskDialog->rect().center();
        m_taskDialog->move(dialogPos);
        m_taskDialog->exec();
    });

    connect(m_taskDialog, &TaskDialog::resumeClicked, m_taskDialog, &TaskDialog::accept);

    // ==========================================
    // 11. 其他信号
    // ==========================================
    connect(m_brewingPage, &BrewingPage::requestBack, this, &MainWindow::showTitle);
    connect(m_brewingPage, &BrewingPage::potionBrewed, this, [](const QString& recipeId, bool success) {
        qDebug() << "收到魔药台信号 - 药水:" << recipeId << " 是否成功:" << success;
    });

    // ==========================================
    // 12. 显示第一个页面
    // ==========================================
    showTitle();
}

MainWindow::~MainWindow()
{
    delete m_titlePage;
    delete m_sortingPage;
    delete m_sortingHatPage;
    delete m_storyPage;
    delete m_brewingPage;
    delete m_dialogPage;
}

void MainWindow::hideAllPages()
{
    m_titlePage->hide();
    m_sortingPage->hide();
    m_sortingHatPage->hide();
    m_storyPage->hide();
    m_brewingPage->hide();
    m_dialogPage->hide();
}

void MainWindow::showTitle()
{
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    hideAllPages();
    m_titlePage->refreshContinueState();
    m_titlePage->show();
}

void MainWindow::showSorting()
{
    hideAllPages();
    m_sortingPage->resetQuiz();
    m_sortingPage->show();
}

void MainWindow::showStory(const QString& nodeId)
{
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    hideAllPages();
    m_storyPage->setNode(nodeId);
    m_storyPage->show();
}

void MainWindow::showBrewing(int taskId)
{
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    hideAllPages();
    m_brewingPage->setupTask(taskId);
    m_brewingPage->show();
}

void MainWindow::showDialog(const QString& charId)
{
    if (m_brewingPage) m_brewingPage->pauseBrewing();
    hideAllPages();
    m_dialogPage->setCharacter(charId);
    m_dialogPage->show();
}

void MainWindow::continueGame()
{
    if (GameData::instance().loadFromDisk()) {
        int task = GameData::instance().save().currentTask;
        if (task == 0) showBrewing(0);
        else if (task == 1 || task == 2) showBrewing(task);
        else showStory("ending");
    } else {
        showSorting();
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Close) {
        QWidget *page = qobject_cast<QWidget*>(watched);
        
        if (page) {
            // 👇 直接阻断关闭！窗口就不会消失，也不会最小化
            event->ignore(); 

            // 直接弹窗确认（用 this 作为父窗口，确保它居中显示在游戏上面）
            int ret = QMessageBox::question(this, "退出确认", 
                "确定要退出游戏吗？\n未保存的进度将会丢失。", 
                QMessageBox::Yes | QMessageBox::No);
            
            if (ret == QMessageBox::Yes) {
                // 玩家确认退出，直接杀掉整个程序
                QApplication::quit();
            }
            // 如果玩家点了 No，因为前面已经 ignore 了，窗口会保持原样，什么都不用做

            return true; 
        }
    }
    return QMainWindow::eventFilter(watched, event);
}