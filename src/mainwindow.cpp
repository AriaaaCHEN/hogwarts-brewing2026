#include "mainwindow.h"

#include <QApplication>
#include <QDebug>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QElapsedTimer>
#include <QCoreApplication>
#include <QSettings>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QSaveFile>
#include <QStandardPaths>

#include "arkclient.h"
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


namespace
{

// 查找 API 配置文件：优先 exe 所在目录，其次当前工作目录及其上级目录。
// 兼容发布版（config.ini 放在 exe 旁边）和 Qt Creator 的 build 子目录。
QString apiConfigFilePath()
{
    QStringList candidatePaths;

    auto appendCandidates = [&candidatePaths](const QString &basePath) {
        QDir dir(basePath);

        for (int depth = 0; depth < 5; ++depth) {
            const QString candidate = dir.filePath("config.ini");

            if (!candidatePaths.contains(candidate)) {
                candidatePaths.append(candidate);
            }

            if (!dir.cdUp()) {
                break;
            }
        }
    };

    appendCandidates(QCoreApplication::applicationDirPath());
    appendCandidates(QDir::currentPath());

    for (const QString &candidate : candidatePaths) {
        const QFileInfo info(candidate);
        if (info.exists() && info.isFile()) {
            return candidate;
        }
    }

    // 未找到时返回 exe 目录下的默认路径，便于定位配置缺失问题。
    return QDir(QCoreApplication::applicationDirPath()).filePath("config.ini");
}

// 关键进度写盘：失败时记日志，并且只弹一次提示，避免反复打断游戏
void saveGameQuietly(const char *where)
{
    if (GameData::instance().saveToDisk()) {
        return;
    }

    qWarning() << "存档保存失败，位置：" << where;

    static bool warned = false;
    if (warned) {
        return;
    }
    warned = true;

    QMessageBox::warning(
        nullptr,
        "存档失败",
        "进度没能写入用户数据目录，可能是磁盘空间不足或目录权限异常。\n"
        "目前还能继续玩，但重启后这部分进度可能丢失。");
}

QString chatHistoryFilePath()
{
    QString dataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (dataDirectory.isEmpty()) {
        dataDirectory =
            QCoreApplication::applicationDirPath() + "/user_data";
    }

    if (!QDir().mkpath(dataDirectory)) {
        qWarning() << "无法创建聊天历史目录：" << dataDirectory;

        return QCoreApplication::applicationDirPath()
               + "/chat_history.json";
    }

    return QDir(dataDirectory).filePath("chat_history.json");
}

}


// ==================== MainWindow 构造函数 ====================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_httpClient(new ArkHttpClient(this))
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

    // 从用户数据目录恢复各角色的聊天上下文。
    loadChatHistories();

    // ==========================================
    // 3. 对接标题页
    // ==========================================

    connect(m_titlePage, &TitlePage::startClicked, this, [this]() {

        // 开始新游戏，彻底重置旧存档
        GameData::instance().resetSave();

        // 新游戏同时清空聊天上下文，并使旧请求回调失效。
        ++m_chatHistoryGeneration;
        m_isRequesting.clear();
        m_chatSessionGenerations.clear();
        m_chatPendingFailure.clear();
        m_chatHistories.clear();
        saveChatHistories();

        hideAllPages();
        m_sortingHatPage->show();
    });

    connect(
        m_titlePage,
        &TitlePage::continueClicked,
        this,
        &MainWindow::continueGame
        );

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

    connect(
        m_sortingHatPage,
        &SortingHatPage::introFinished,
        this,
        &MainWindow::showSorting
        );

    // ==========================================
    // 5. 对接分院答题页
    // ==========================================

    connect(m_sortingPage, &SortingPage::finished, this,
            [this](const QString &house) {

                GameData::instance().save().house = house;
                saveGameQuietly("undo:sorting finished");

                // 分院完成后播放对应的最终确定台词
                QString nodeId = "sorting_done_g";

                if (house == "slytherin") {
                    nodeId = "sorting_done_s";
                }
                else if (house == "ravenclaw") {
                    nodeId = "sorting_done_r";
                }
                else if (house == "hufflepuff") {
                    nodeId = "sorting_done_h";
                }

                showStory(nodeId);
            });

    // ==========================================
    // 6. 对接魔药台任务完成逻辑
    // ==========================================

    connect(m_brewingPage, &BrewingPage::taskFinished, this,
            [this](int taskId) {

                if (taskId < 0 || taskId > 2) return;

                // 旧信号防护：只有任务号仍是存档里的当前任务才处理。
                // BrewingPage 恢复「瓶数已达标」的存档时会补发一次 taskFinished，
                // 如果玩家在那之前切页或开了新游戏，这条信号已经过期，
                // 不校验就会把新游戏的 currentTask 多推一格、播错剧情。
                if (taskId != GameData::instance().save().currentTask) {
                    qWarning() << "忽略过期的任务完成信号：" << taskId
                               << "，当前任务：" << GameData::instance().save().currentTask;
                    return;
                }

                // 先把任务号推进并清掉旧任务瓶数，再切剧情。
                // 清瓶数必须放在这里：BrewingPage 在成品图展示期间不能提前清，
                // 否则玩家在 2 秒内退出，存档会变成「旧任务 + 0 瓶」。
                GameData::instance().save().currentTask = taskId + 1;

                const TaskDef finishedTask =
                    GameData::instance().taskById(taskId);
                for (const auto &target : finishedTask.targets) {
                    GameData::instance().save().bottleProgress.remove(target.first);
                }

                if (taskId == 0) {

                    showStory("hagrid_tut_done");

                } else if (taskId == 1) {

                    showStory("hermione_meet_1");

                } else {

                    // 任务二做完直接进结尾，学院同学那句已经删掉
                    showStory("ending_1");
                }

                // 保存任务进度
                saveGameQuietly("undo:task finished");
            });

    // ==========================================
    // 7. 对接剧情页
    // ==========================================

    connect(m_storyPage, &StoryPage::continueClicked, this, [this]() {

        int task = GameData::instance().save().currentTask;
        Q_UNUSED(task);

        // 获取当前正在播放的剧情节点
        QString currentNode =
            m_storyPage->property("currentNode").toString();

        if (currentNode == "sorting_done_g" ||
            currentNode == "sorting_done_s" ||
            currentNode == "sorting_done_r" ||
            currentNode == "sorting_done_h") {

            showStory("hagrid_intro_1");
        }
        else if (currentNode == "hagrid_intro_1") {

            showStory("hagrid_intro_2");
        }
        else if (currentNode == "hagrid_intro_2") {

            showBrewing(0);
        }
        else if (currentNode == "hagrid_tut_done") {

            showStory("task1_open");
        }
        else if (currentNode == "task1_open") {

            showBrewing(1);
        }
        else if (currentNode == "hermione_meet_1") {

            showStory("hermione_meet_2");
        }
        else if (currentNode == "hermione_meet_2") {

            showStory("hermione_meet_3");
        }
        else if (currentNode == "hermione_meet_3") {

            showStory("hermione_meet_4");
        }
        else if (currentNode == "hermione_meet_4") {

            showStory("unlock_hint_hermione");
        }
        else if (currentNode == "hagrid_tut_fail" ||
                 currentNode == "fail_task1" ||
                 currentNode == "fail_task2") {

            // 失败节点播完后，回到对应任务的操作台重试
            showBrewing(GameData::instance().save().currentTask);
        }
        else if (currentNode == "unlock_hint_hermione") {

            showStory("task2_open");
        }
        else if (currentNode == "task2_open") {

            showBrewing(2);
        }
        else if (currentNode == "ending_1") {

            showStory("ending_2");
        }
        else if (currentNode == "ending_2") {

            showStory("ending_3");
        }
        else if (currentNode == "ending_3") {

            showStory("ending_4");
        }
        else if (currentNode == "ending_4") {

            showStory("ending_credit");
        }
        else if (currentNode == "ending_credit") {

            // 全部剧情结束：标记已通关、清掉剧情节点，然后直接退出游戏，不再回到开始页
            GameData::instance().save().currentTask = 3;
            GameData::instance().save().currentNode.clear();
            saveGameQuietly("undo:ending credit");
            qApp->quit();
        }
        else {

            // 兜底，防止卡死
            showTitle();
        }
    });

    // ==========================================
    // 8. 聊天列表和聊天详情
    // ==========================================

    connect(m_brewingPage, &BrewingPage::navDialogClicked, this, [this]() {

        m_chatListPage->refreshList();

        QPoint globalPos = m_brewingPage->mapToGlobal(m_brewingPage->rect().center());
        QPoint dialogPos = globalPos - m_chatListPage->rect().center();

        m_chatListPage->move(dialogPos);
        m_chatListPage->open();
    });

    connect(m_chatListPage, &ChatListPage::requestBack, this, [this]() {
        m_chatListPage->accept();
    });

    connect(m_chatListPage, &ChatListPage::characterSelected, this,
            [this](const QString &charId) {

                m_chatListPage->hide();
                m_chatDialog->setCharacter(charId);

                // 首次进入角色聊天时，把界面显示的开场白也写入上下文。
                // 这样玩家看到的开场白与模型收到的历史保持一致。
                ensureChatHistoryInitialized(charId);

                // 按配置决定是否回放该角色已有的聊天记录。
                const QSettings settings(apiConfigFilePath(), QSettings::IniFormat);
                const bool restoreHistory =
                    settings.value("chat/restoreHistory", true).toBool();

                if (restoreHistory) {
                    m_chatDialog->setHistory(m_chatHistories.value(charId));
                } else {
                    // restoreHistory=false 表示「开始新对话」：
                    // 界面重新显示开场白，模型上下文也必须同步清空，
                    // 否则模型还记着上一轮聊天，UI 和实际上下文会对不上。
                    // 同时递增该角色自己的会话版本，让旧请求回来时被丢弃。
                    ++m_chatSessionGenerations[charId];
                    m_isRequesting[charId] = false;
                    m_chatPendingFailure.remove(charId);
                    m_chatHistories.insert(charId, QJsonArray());
                    ensureChatHistoryInitialized(charId);
                    saveChatHistories();
                }

                // 如果该角色的请求仍在进行，重新进入时继续显示加载状态。
                m_chatDialog->setLoading(m_isRequesting.value(charId, false));

                // 上次请求失败时聊天窗口不在前台：补一条可见提示，
                // 否则玩家只会看到一条没有回复的用户消息。
                if (m_chatPendingFailure.value(charId, false)) {
                    m_chatDialog->appendNotice(
                        QStringLiteral("请求失败，请检查网络或 API 配置。"));
                    m_chatDialog->setLoading(false);
                    m_chatPendingFailure[charId] = false;
                    // 提示已经补发给玩家，同步磁盘，重启后不再重复提示
                    saveChatHistories();
                }

                // 上次聊天记录没能写进磁盘：在这里补一条非阻塞提示，
                // 只提示一次，不弹框也不打断游戏流程。
                if (m_chatSaveFailurePending) {
                    m_chatDialog->appendNotice(
                        QStringLiteral("聊天记录未能写入磁盘，重启后可能丢失。请检查磁盘空间或目录权限。"));
                    m_chatSaveFailurePending = false;
                    m_chatSaveFailureNotified = true;
                }

                QPoint globalPos =
                    m_brewingPage->mapToGlobal(m_brewingPage->rect().center());
                QPoint dialogPos =
                    globalPos - m_chatDialog->rect().center();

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

    // ==================== 聊天消息发送与自动回复 ====================

    connect(m_chatDialog, &ChatDialog::sendMessage, this,
            [this](const QString &text) {

                const QString currentChatId =
                    m_chatDialog->getCurrentCharId();

                // 由 sendChatApiRequest 先检查请求锁，再同时写入界面和历史，
                // 避免重复请求被忽略后，界面却残留一条未发送的用户消息。
                sendChatApiRequest(currentChatId, text);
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

    // 【合并自版本二】：新游戏路由逻辑
    connect(m_menuDialog, &MenuDialog::newGameClicked, this, [this]() {
        m_menuDialog->accept();
        GameData::instance().resetSave();

        // 新游戏清空聊天历史；旧请求即使稍后返回也不能写回新游戏。
        ++m_chatHistoryGeneration;
        m_isRequesting.clear();
        m_chatSessionGenerations.clear();
        m_chatPendingFailure.clear();
        m_chatHistories.clear();
        saveChatHistories();

        hideAllPages();
        m_sortingHatPage->show();
    });

    connect(m_menuDialog, &MenuDialog::backToTitleClicked, this, [this]() {
        m_menuDialog->accept();
        showTitle();
    });

    connect(m_menuDialog, &MenuDialog::saveClicked, this, [this]() {
        if (GameData::instance().saveToDisk()) {
            QMessageBox::information(this, "保存成功", "游戏进度已成功保存！");
        } else {
            QMessageBox::warning(this, "保存失败", "无法写入存档，请检查磁盘空间！");
        }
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

    connect(m_brewingPage, &BrewingPage::potionBrewed, this,
            [this](const QString &recipeId, bool success) {
                Q_UNUSED(recipeId);
                if (!success) {
                    int task = GameData::instance().save().currentTask;
                    if (task == 0) showStory("hagrid_tut_fail");
                    else if (task == 1) showStory("fail_task1");
                    else if (task == 2) showStory("fail_task2");
                }
            });

    // ==========================================
    // 12. 显示第一个页面
    // ==========================================

    showTitle();
}


// ==================== 聊天历史持久化 ====================

void MainWindow::loadChatHistories()
{
    m_chatHistories.clear();
    m_chatPendingFailure.clear();

    const QString path = chatHistoryFilePath();
    QFile file(path);

    if (!file.exists()) {
        return;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "聊天历史文件打开失败：" << file.errorString();
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    file.close();

    if (parseError.error != QJsonParseError::NoError
        || !document.isObject()) {
        qWarning() << "聊天历史文件损坏：" << parseError.errorString();
        return;
    }

    const QJsonObject root = document.object();
    const QJsonValue historiesValue = root.value("histories");

    if (!historiesValue.isObject()) {
        qWarning() << "聊天历史文件缺少 histories 对象。";
        return;
    }

    const QJsonObject historiesObject = historiesValue.toObject();

    for (auto it = historiesObject.constBegin();
         it != historiesObject.constEnd();
         ++it) {

        if (!it.value().isArray()) {
            continue;
        }

        QJsonArray conversationMessages;
        bool hasAnyValidMessage = false;

        const QJsonArray sourceMessages = it.value().toArray();

        for (const QJsonValue &value : sourceMessages) {
            if (!value.isObject()) {
                continue;
            }

            const QJsonObject message = value.toObject();
            const QString role = message.value("role").toString();
            const QString content = message.value("content").toString();

            if (content.trimmed().isEmpty()) {
                continue;
            }

            if (role == "system") {
                // 加载时不保留旧 system 文本，下面统一使用当前 persona。
                hasAnyValidMessage = true;
                continue;
            }

            if (role != "user" && role != "assistant") {
                continue;
            }

            QJsonObject normalizedMessage;
            normalizedMessage.insert("role", role);
            normalizedMessage.insert("content", content);

            conversationMessages.append(normalizedMessage);
            hasAnyValidMessage = true;
        }

        if (!hasAnyValidMessage) {
            continue;
        }

        QJsonArray normalizedHistory;

        QJsonObject systemMessage;
        systemMessage.insert("role", "system");
        systemMessage.insert(
            "content",
            GameData::instance().getCharacterPersona(it.key()));

        normalizedHistory.append(systemMessage);

        for (const QJsonValue &message : conversationMessages) {
            normalizedHistory.append(message);
        }

        m_chatHistories.insert(it.key(), normalizedHistory);
    }

    // 恢复「上次请求失败、还没给玩家提示」的标记。
    // 旧版本文件没有 pendingFailure 字段时，这里得到空对象，行为不变。
    const QJsonObject pendingFailureObject =
        root.value("pendingFailure").toObject();

    for (auto it = pendingFailureObject.constBegin();
         it != pendingFailureObject.constEnd();
         ++it) {
        if (it.value().toBool()) {
            m_chatPendingFailure.insert(it.key(), true);
        }
    }

    qDebug() << "已恢复角色聊天历史：" << m_chatHistories.size() << "个角色";
}


bool MainWindow::saveChatHistories()
{
    const QString path = chatHistoryFilePath();

    QJsonObject historiesObject;

    for (auto it = m_chatHistories.constBegin();
         it != m_chatHistories.constEnd();
         ++it) {
        historiesObject.insert(it.key(), it.value());
    }

    // 请求失败的标记也一起落盘：只存在内存里的话，
    // 玩家关掉窗口直接退出，重启后会看到一条没有解释的用户消息。
    QJsonObject pendingFailureObject;
    for (auto it = m_chatPendingFailure.constBegin();
         it != m_chatPendingFailure.constEnd();
         ++it) {
        if (it.value()) {
            pendingFailureObject.insert(it.key(), true);
        }
    }

    QJsonObject root;
    root.insert("version", 1);
    root.insert("histories", historiesObject);
    root.insert("pendingFailure", pendingFailureObject);

    const QByteArray data =
        QJsonDocument(root).toJson(QJsonDocument::Indented);

    QSaveFile file(path);

    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "聊天历史文件打开失败：" << file.errorString();
        notifyChatSaveFailureIfVisible();
        return false;
    }

    const qint64 bytesWritten = file.write(data);

    if (bytesWritten != data.size()) {
        qWarning() << "聊天历史写入失败：" << file.errorString();
        file.cancelWriting();
        notifyChatSaveFailureIfVisible();
        return false;
    }

    if (!file.commit()) {
        qWarning() << "聊天历史提交失败：" << file.errorString();
        notifyChatSaveFailureIfVisible();
        return false;
    }

    // 成功落盘说明故障已经结束，清掉待提示和“本段已提示”状态；
    // 否则下次打开聊天还会看到已经过期的保存失败提示。
    m_chatSaveFailurePending = false;
    m_chatSaveFailureNotified = false;
    return true;
}


void MainWindow::notifyChatSaveFailureIfVisible()
{
    // 同一段连续写盘故障只提示一次；后续每次保存失败不再重复追加。
    if (m_chatSaveFailureNotified) {
        m_chatSaveFailurePending = false;
        return;
    }

    // 窗口没开时保留 m_chatSaveFailurePending，等下次打开聊天再提示
    if (!m_chatDialog || !m_chatDialog->isVisible()) {
        m_chatSaveFailurePending = true;
        return;
    }

    m_chatDialog->appendNotice(
        QStringLiteral("聊天记录未能写入磁盘，重启后可能丢失。请检查磁盘空间或目录权限。"));
    m_chatSaveFailurePending = false;
    m_chatSaveFailureNotified = true;
}


// ==================== 聊天历史辅助处理 ====================

void MainWindow::ensureChatHistoryInitialized(const QString &charId)
{
    if (charId.trimmed().isEmpty()) {
        return;
    }

    QJsonArray history = m_chatHistories.value(charId);

    if (history.isEmpty()) {
        QJsonObject systemMessage;
        systemMessage.insert("role", "system");
        systemMessage.insert(
            "content",
            GameData::instance().getCharacterPersona(charId));
        history.append(systemMessage);

        const QString greeting = m_chatDialog->getCurrentGreeting().trimmed();

        if (!greeting.isEmpty()) {
            QJsonObject greetingMessage;
            greetingMessage.insert("role", "assistant");
            greetingMessage.insert("content", greeting);
            history.append(greetingMessage);
        }
    } else {
        // 确保第一条消息始终是当前角色的人设。
        if (history.first().isObject()
            && history.first().toObject().value("role").toString() == "system") {

            QJsonObject systemMessage = history.first().toObject();
            systemMessage.insert(
                "content",
                GameData::instance().getCharacterPersona(charId));
            history.replace(0, systemMessage);
        } else {
            QJsonObject systemMessage;
            systemMessage.insert("role", "system");
            systemMessage.insert(
                "content",
                GameData::instance().getCharacterPersona(charId));
            history.prepend(systemMessage);
        }

        // 兼容旧版只保存了 system、没有任何对话内容的历史。
        if (history.size() == 1) {
            const QString greeting =
                m_chatDialog->getCurrentGreeting().trimmed();

            if (!greeting.isEmpty()) {
                QJsonObject greetingMessage;
                greetingMessage.insert("role", "assistant");
                greetingMessage.insert("content", greeting);
                history.append(greetingMessage);
            }
        }
    }

    m_chatHistories.insert(charId, history);
    saveChatHistories();
}


void MainWindow::trimChatHistory(QJsonArray &history, int historyLimit) const
{
    const int safeHistoryLimit = qBound(1, historyLimit, 100);
    const int maxMessageCount = safeHistoryLimit * 2 + 1;

    if (history.isEmpty()) {
        return;
    }

    int firstConversationIndex = 0;

    if (history.first().isObject()
        && history.first().toObject().value("role").toString() == "system") {
        firstConversationIndex = 1;
    }

    // 超限时优先删除最旧的一整组 user/assistant。
    // 如果历史本身已经是不完整消息，则只删除最旧的孤立消息，
    // 不会误删 system 人设，也不会跳过后面的完整对话。
    while (history.size() > maxMessageCount
           && history.size() > firstConversationIndex) {

        const QString firstRole =
            history.at(firstConversationIndex).toObject()
                .value("role").toString();

        if (firstRole == "user"
            && firstConversationIndex + 1 < history.size()) {

            const QString nextRole =
                history.at(firstConversationIndex + 1).toObject()
                    .value("role").toString();

            history.removeAt(firstConversationIndex);

            if (nextRole == "assistant"
                && firstConversationIndex < history.size()) {
                history.removeAt(firstConversationIndex);
            }
        } else {
            history.removeAt(firstConversationIndex);
        }
    }
}


// ==================== OpenAI 兼容 API 请求 ====================

void MainWindow::sendChatApiRequest(const QString &charId,
                                    const QString &userText)
{
    if (charId.trimmed().isEmpty() || userText.trimmed().isEmpty()) {
        return;
    }

    // 同一角色同时只允许一条请求；不同角色可以并行请求。
    if (m_isRequesting.value(charId, false)) {
        qDebug() << "该角色已有请求正在等待回复，忽略本次发送：" << charId;
        return;
    }

    m_isRequesting[charId] = true;

    // ==================== 1. 读取外部 config.ini ====================

    // 保留项目现有配置位置，方便继续使用当前 config.ini。
    const QString configPath = apiConfigFilePath();

    // 明确打印最终采用的配置绝对路径，避免改了项目根目录的 config.ini
    // 却不知道程序实际读的是 exe 旁边那一份。
    qInfo() << "读取 API 配置文件：" << QFileInfo(configPath).absoluteFilePath();

    const QSettings settings(configPath, QSettings::IniFormat);

    // 火山方舟 Chat Completions 官方数据面接口。
    // URL 和 Endpoint ID 提供默认值；API Key 只从 config.ini 读取，不写进源码。
    const QString apiUrl =
        settings.value(
                    "api/url",
                    "https://ark.cn-beijing.volces.com/api/v3/chat/completions"
                    ).toString().trimmed();

    const QString apiKey =
        settings.value("api/key").toString().trimmed();

    const QString modelName =
        settings.value("api/model", "ep-20261125170752-26vb5")
            .toString().trimmed();

    const int timeoutMs =
        qMax(1000, settings.value("api/timeout", 30000).toInt());

    const double temperature =
        qBound(0.0,
               settings.value("api/temperature", 0.7).toDouble(),
               2.0);

    const int historyLimit =
        qBound(1, settings.value("chat/historyLimit", 12).toInt(), 100);

    const bool fallbackOnError =
        settings.value("chat/fallbackOnError", true).toBool();

    // ==================== 2. 更新界面和历史 ====================

    if (m_chatDialog->getCurrentCharId() == charId) {
        m_chatDialog->appendMessage("我", userText);
        m_chatDialog->setLoading(true);
    }

    QJsonArray history = m_chatHistories.value(charId);

    if (history.isEmpty()
        || !history.first().isObject()
        || history.first().toObject().value("role").toString() != "system") {

        QJsonObject systemMessage;
        systemMessage.insert("role", "system");
        systemMessage.insert(
            "content",
            GameData::instance().getCharacterPersona(charId));
        history.prepend(systemMessage);
    } else {
        QJsonObject systemMessage = history.first().toObject();
        systemMessage.insert(
            "content",
            GameData::instance().getCharacterPersona(charId));
        history.replace(0, systemMessage);
    }

    QJsonObject userMessage;
    userMessage.insert("role", "user");
    userMessage.insert("content", userText);
    history.append(userMessage);

    trimChatHistory(history, historyLimit);

    m_chatHistories.insert(charId, history);

    // 先保存用户消息，避免请求期间程序异常退出导致消息完全丢失。
    saveChatHistories();

    // ==================== 3. 检查 API 配置 ====================

    if (apiUrl.isEmpty() || apiKey.isEmpty() || modelName.isEmpty()) {
        const QString reason =
            QStringLiteral("API 配置不完整，请检查 [api] 下的 url、key、model");

        m_isRequesting[charId] = false;

        // 配置缺失和网络失败保持一致：关掉兜底就明确提示，不偷偷用本地回复
        if (fallbackOnError) {
            useLocalFallbackReply(charId);
        } else {
            showChatFailureNotice(charId, reason);
        }
        return;
    }

    const QUrl requestUrl(apiUrl);

    if (!requestUrl.isValid()
        || requestUrl.scheme().compare(QStringLiteral("https"),
                                       Qt::CaseInsensitive) != 0
        || requestUrl.host().isEmpty()) {

        const QString reason =
            QStringLiteral("API URL 无效，必须填写有效的 HTTPS 地址");

        m_isRequesting[charId] = false;

        if (fallbackOnError) {
            useLocalFallbackReply(charId);
        } else {
            showChatFailureNotice(charId, reason);
        }

        return;
    }

    // ==================== 4. 构建请求 JSON ====================

    QJsonObject requestBody;
    requestBody.insert("model", modelName);
    requestBody.insert("messages", history);
    requestBody.insert("temperature", temperature);

    const QByteArray requestData =
        QJsonDocument(requestBody).toJson(QJsonDocument::Compact);

    qDebug() << "正在向 AI API 发送请求，角色：" << charId;

    QElapsedTimer timer;
    timer.start();

    const int requestGeneration = m_chatHistoryGeneration;
    const int requestSession = m_chatSessionGenerations.value(charId, 0);

    // ==================== 5. 发送请求并处理响应 ====================

    m_httpClient->post(
        requestUrl,
        requestData,
        apiKey,
        timeoutMs,
        [this,
         charId,
         fallbackOnError,
         historyLimit,
         requestGeneration,
         requestSession,
         timer](bool transportOk,
                const QByteArray &responseData,
                const QString &transportError) {

            // 新游戏已经开始，或该角色已经开启了新会话时，
            // 忽略旧请求的回调，避免把上一轮回复写进新对话。
            if (requestGeneration != m_chatHistoryGeneration
                || requestSession != m_chatSessionGenerations.value(charId, 0)) {
                return;
            }

            m_isRequesting[charId] = false;

            auto fail = [this, charId, fallbackOnError](const QString &reason) {
                if (fallbackOnError) {
                    // 用户消息保留在历史中；本地回复也会追加到历史，
                    // 保证界面显示内容与下一次请求上下文一致。
                    useLocalFallbackReply(charId);
                } else {
                    // 关闭兜底时不能只写日志，否则玩家看到的是一句没有回复的独白
                    showChatFailureNotice(charId, reason);
                }

                // fallbackOnError=false 时保留已显示、已保存的用户消息，
                // 不再像旧实现那样只回滚内存历史而留下界面气泡。
            };

            if (!transportOk) {
                fail(transportError);
                return;
            }

            QJsonParseError parseError;

            const QJsonDocument responseDocument =
                QJsonDocument::fromJson(responseData, &parseError);

            if (parseError.error != QJsonParseError::NoError
                || !responseDocument.isObject()) {

                fail(QStringLiteral("返回 JSON 解析失败：")
                     + parseError.errorString());
                return;
            }

            const QJsonObject responseObject =
                responseDocument.object();

            if (responseObject.contains("error")) {
                const QJsonObject errorObject =
                    responseObject.value("error").toObject();

                fail(errorObject.value("message").toString(
                    QStringLiteral("API 返回错误")));
                return;
            }

            const QJsonArray choices =
                responseObject.value("choices").toArray();

            if (choices.isEmpty() || !choices.first().isObject()) {
                fail(QStringLiteral("返回中没有有效 choices"));
                return;
            }

            const QJsonObject choiceObject =
                choices.first().toObject();

            const QJsonObject messageObject =
                choiceObject.value("message").toObject();

            const QString aiReply =
                messageObject.value("content").toString().trimmed();

            if (aiReply.isEmpty()) {
                fail(QStringLiteral("API 返回内容为空"));
                return;
            }

            // 成功：把 assistant 回复写入该角色的历史。
            QJsonArray updatedHistory =
                m_chatHistories.value(charId);

            QJsonObject assistantMessage;
            assistantMessage.insert("role", "assistant");
            assistantMessage.insert("content", aiReply);

            updatedHistory.append(assistantMessage);
            trimChatHistory(updatedHistory, historyLimit);

            m_chatHistories.insert(charId, updatedHistory);
            saveChatHistories();

            qDebug() << "AI 回复成功，角色：" << charId
                     << "耗时" << timer.elapsed() << "ms";

            // 只有当前打开的角色才更新当前聊天窗口。
            if (m_chatDialog->getCurrentCharId() == charId) {
                if (m_chatDialog->isVisible()) {
                    m_chatDialog->appendMessage(
                        GameData::instance().getCharacterName(charId),
                        aiReply);
                }

                m_chatDialog->setLoading(false);
            }
        });
}


// ==================== 请求失败的可见提示 ====================

void MainWindow::showChatFailureNotice(const QString &charId,
                                       const QString &reason)
{
    qWarning() << "AI 请求失败：" << reason;

    // 聊天窗口不在前台（已关闭或切到别的角色）时，先把失败记到该角色名下，
    // 下次打开这个角色再补提示；不能只追加到隐藏控件，setCharacter() 会清掉它。
    if (!m_chatDialog->isVisible()
        || m_chatDialog->getCurrentCharId() != charId) {
        m_chatPendingFailure[charId] = true;
        // 立即落盘，避免玩家直接退出后重启看不到这条提示
        saveChatHistories();
        return;
    }

    // 只加界面提示，不写进聊天历史，避免把错误信息喂给模型
    m_chatDialog->appendNotice(
        QStringLiteral("请求失败，请检查网络或 API 配置。"));
    m_chatDialog->setLoading(false);

    // 提示已经显示出来，内存标记清掉并同步磁盘，免得重启后重复提示
    if (m_chatPendingFailure.value(charId, false)) {
        m_chatPendingFailure[charId] = false;
        saveChatHistories();
    }
}


// ==================== 本地兜底回复（接口不可用时使用） ====================

void MainWindow::useLocalFallbackReply(const QString &charId)
{
    if (charId.trimmed().isEmpty()) {
        return;
    }

    const QString replySender =
        GameData::instance().getCharacterName(charId);

    QString replyText =
        GameData::instance().getRandomOpener(charId);

    if (replyText.trimmed().isEmpty()) {
        replyText = "我听到了。";
    }

    // 本地兜底回复也必须写入聊天上下文，避免 UI 与 API 历史脱节。
    QJsonArray history = m_chatHistories.value(charId);

    if (history.isEmpty()
        || !history.first().isObject()
        || history.first().toObject().value("role").toString() != "system") {

        QJsonObject systemMessage;
        systemMessage.insert("role", "system");
        systemMessage.insert(
            "content",
            GameData::instance().getCharacterPersona(charId));
        history.prepend(systemMessage);
    }

    QJsonObject assistantMessage;
    assistantMessage.insert("role", "assistant");
    assistantMessage.insert("content", replyText);

    history.append(assistantMessage);

    const QSettings settings(apiConfigFilePath(), QSettings::IniFormat);

    const int historyLimit =
        qBound(1, settings.value("chat/historyLimit", 12).toInt(), 100);

    trimChatHistory(history, historyLimit);

    m_chatHistories.insert(charId, history);
    saveChatHistories();

    if (m_chatDialog->getCurrentCharId() == charId) {
        if (m_chatDialog->isVisible()) {
            m_chatDialog->appendMessage(replySender, replyText);
        }

        m_chatDialog->setLoading(false);
    }
}


// ==================== MainWindow 析构函数 ====================

MainWindow::~MainWindow()
{
    // 退出程序前再保存一次聊天历史，确保最后一轮上下文落盘。
    saveChatHistories();

    delete m_titlePage;
    delete m_sortingPage;
    delete m_sortingHatPage;
    delete m_storyPage;
    delete m_brewingPage;
    delete m_dialogPage;
}


// ==================== 隐藏所有游戏页面 ====================

void MainWindow::hideAllPages()
{
    m_titlePage->hide();
    m_sortingPage->hide();
    m_sortingHatPage->hide();
    m_storyPage->hide();
    m_brewingPage->hide();
    m_dialogPage->hide();
}


// ==================== 显示标题页 ====================

void MainWindow::showTitle()
{
    if (m_brewingPage) {
        m_brewingPage->pauseBrewing();
    }

    // 返回标题页时清除剧情节点；仅在确实清除了节点时写盘，
    // 避免程序启动时 showTitle() 覆盖已有存档。
    if (!GameData::instance().save().currentNode.isEmpty()) {
        GameData::instance().save().currentNode.clear();
        saveGameQuietly("undo:back to title");
    }

    hideAllPages();

    m_titlePage->refreshContinueState();
    m_titlePage->show();
}


// ==================== 显示分院答题页 ====================

void MainWindow::showSorting()
{
    hideAllPages();

    m_sortingPage->resetQuiz();
    m_sortingPage->show();
}


// ==================== 显示剧情页 ====================

void MainWindow::showStory(const QString &nodeId)
{
    if (m_brewingPage) {
        m_brewingPage->pauseBrewing();
    }

    // 记录当前剧情节点，确保中途退出后可以从该节点继续。
    GameData::instance().save().currentNode = nodeId;
    saveGameQuietly("undo:show story");

    // 连续点击「继续」时剧情页本来就是可见的。此时不要再 hide/show 一次：
    // Windows 下窗口先隐藏再显示会短暂露出桌面，表现为偶发闪屏。
    const bool storyPageVisible = m_storyPage->isVisible();
    if (!storyPageVisible) {
        hideAllPages();
    }

    m_storyPage->setNode(nodeId);

    if (storyPageVisible) {
        m_storyPage->raise();
    } else {
        m_storyPage->show();
    }
}


// ==================== 显示魔药操作台 ====================

void MainWindow::showBrewing(int taskId)
{
    if (m_brewingPage) {
        m_brewingPage->pauseBrewing();
    }

    // 进入操作台后不再处于剧情节点，清除并同步存档。
    if (!GameData::instance().save().currentNode.isEmpty()) {
        GameData::instance().save().currentNode.clear();
        saveGameQuietly("undo:show brewing");
    }

    hideAllPages();

    m_brewingPage->setupTask(taskId);
    m_brewingPage->show();
}


// ==================== 显示角色对话页 ====================

void MainWindow::showDialog(const QString &charId)
{
    if (m_brewingPage) {
        m_brewingPage->pauseBrewing();
    }

    hideAllPages();

    m_dialogPage->setCharacter(charId);
    m_dialogPage->show();
}


// ==================== 继续游戏 ====================

void MainWindow::continueGame()
{
    if (GameData::instance().loadFromDisk()) {

        // 如果上次退出时正在播放剧情，优先恢复剧情节点。
        QString savedNode = GameData::instance().save().currentNode;
        if (!savedNode.isEmpty()) {
            showStory(savedNode);
            return;
        }

        int task = GameData::instance().save().currentTask;

        // 已通关：不再重播 ending_1，给个提示回到标题页
        if (task >= 3) {
            QMessageBox::information(this,
                                     "已通关",
                                     "你已经完成了全部课程。\n想再玩一遍的话，点标题页的「新游戏」。");
            showTitle();
            return;
        }

        if (task == 0) {
            showBrewing(0);
        } else if (task == 1 || task == 2) {
            showBrewing(task);
        } else {
            showStory("ending_1");
        }

    } else {
        showSorting();
    }
}


// ==================== 统一窗口关闭处理 ====================

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Close) {

        QWidget *page = qobject_cast<QWidget *>(watched);

        if (page) {
            // 阻断窗口直接关闭
            event->ignore();

            // 弹出退出确认
            int ret = QMessageBox::question(
                this,
                "退出确认",
                "确定要退出游戏吗？\n未保存的进度将会丢失。",
                QMessageBox::Yes | QMessageBox::No
                );

            if (ret == QMessageBox::Yes) {
                QApplication::quit();
            }

            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}