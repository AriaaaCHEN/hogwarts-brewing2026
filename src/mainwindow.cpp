#include "mainwindow.h"

#include <QApplication>
#include <QPushButton>
#include <QDebug>
#include <QTimer>
#include <QMessageBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QRandomGenerator>
#include <QJsonValue>
#include <QElapsedTimer>

#include <QCoreApplication>
#include <QSettings>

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

    // ==========================================
    // 3. 对接标题页
    // ==========================================

    connect(m_titlePage, &TitlePage::startClicked, this, [this]() {

        // 开始新游戏，彻底重置旧存档
        GameData::instance().resetSave();

        // 新游戏同时清空聊天上下文
        m_chatHistories.clear();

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
                GameData::instance().saveToDisk();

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
            [this](int taskId, int /*stars*/) { // stars参数废弃，直接忽略

                if (taskId == 0) {

                    showStory("hagrid_tut_done");
                    GameData::instance().save().currentTask = 1;

                } else if (taskId == 1) {

                    showStory("hermione_meet_1");
                    GameData::instance().save().currentTask = 2;

                } else if (taskId == 2) {

                    // 任务二做完，根据玩家学院决定播放哪个剧情
                    QString house = GameData::instance().save().house;
                    QString nodeId = "house_first_g";

                    if (house == "slytherin") {
                        nodeId = "house_first_s";
                    }
                    else if (house == "ravenclaw") {
                        nodeId = "house_first_r";
                    }
                    else if (house == "hufflepuff") {
                        nodeId = "house_first_h";
                    }

                    showStory(nodeId);

                    GameData::instance().save().currentTask = 3;
                }

                // 保存任务进度
                GameData::instance().saveToDisk();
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
        else if (currentNode == "house_first_g" ||
                 currentNode == "house_first_s" ||
                 currentNode == "house_first_r" ||
                 currentNode == "house_first_h") {

            showStory("unlock_hint_house");
        }
        else if (currentNode == "unlock_hint_house") {

            showStory("ending_1");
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

            showTitle();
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

                // 按配置决定是否回放该角色已有的聊天记录
                const QSettings settings(QCoreApplication::applicationDirPath() + "/config.ini",
                                         QSettings::IniFormat);
                const bool restoreHistory = settings.value("chat/restoreHistory", true).toBool();

                if (restoreHistory) {
                    m_chatDialog->setHistory(m_chatHistories.value(charId));
                }

                m_chatDialog->setLoading(false);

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

    // ==================== 聊天消息发送与自动回复 ====================

    connect(m_chatDialog, &ChatDialog::sendMessage, this,
            [this](const QString &text) {

                m_chatDialog->appendMessage("我", text);

                const QString currentChatId = m_chatDialog->getCurrentCharId();

                // 四个角色统一走 AI 接口，模型/密钥/地址全部来自 config.ini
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
        m_chatHistories.clear();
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


// ==================== OpenAI 兼容 API 请求 ====================

void MainWindow::sendChatApiRequest(const QString &charId, const QString &userText)
{
    // ==================== 1. 读取外部 config.ini ====================
    // 配置文件放在 exe 同目录，改密钥/换模型不需要重新编译
    const QSettings settings(QCoreApplication::applicationDirPath() + "/config.ini",
                             QSettings::IniFormat);

    const QString apiUrl = settings.value("api/url").toString().trimmed();
    const QString apiKey = settings.value("api/key").toString().trimmed();
    const QString modelName = settings.value("api/model").toString().trimmed();

    const int timeoutMs = settings.value("api/timeout", 30000).toInt();
    const double temperature = settings.value("api/temperature", 0.7).toDouble();
    const int historyLimit = qMax(1, settings.value("chat/historyLimit", 12).toInt());
    const bool fallbackOnError = settings.value("chat/fallbackOnError", true).toBool();

    // ==================== 2. 并发锁：同一角色同时只允许一条请求 ====================
    if (m_isRequesting.value(charId, false)) {
        qDebug() << "该角色已有请求在等待回复，忽略本次发送：" << charId;
        return;
    }
    m_isRequesting[charId] = true;

    if (m_chatDialog->getCurrentCharId() == charId) {
        m_chatDialog->setLoading(true);
    }

    // ==================== 3. 组装上下文（system 人设 + 用户消息） ====================
    QJsonArray history = m_chatHistories.value(charId);

    if (history.isEmpty()
        || history.first().toObject().value("role").toString() != "system") {

        QJsonObject systemMessage;
        systemMessage.insert("role", "system");
        systemMessage.insert("content", GameData::instance().getCharacterPersona(charId));
        history.prepend(systemMessage);
    }

    QJsonObject userMessage;
    userMessage.insert("role", "user");
    userMessage.insert("content", userText);
    history.append(userMessage);

    // 只保留 system + 最近 N 轮（每轮一问一答共两条）
    const int maxKeep = historyLimit * 2 + 1;
    while (history.size() > maxKeep) {
        history.removeAt(1);
    }

    m_chatHistories.insert(charId, history);

    // ==================== 4. 配置缺失：直接走本地兜底 ====================
    if (apiUrl.isEmpty() || apiKey.isEmpty() || modelName.isEmpty()) {
        qDebug() << "config.ini 缺少 url/key/model，使用本地兜底回复。";
        m_isRequesting[charId] = false;
        useLocalFallbackReply(charId);
        return;
    }

    // ==================== 5. 发送请求 ====================
    QJsonObject requestBody;
    requestBody.insert("model", modelName);
    requestBody.insert("messages", history);
    requestBody.insert("temperature", temperature);

    const QByteArray requestData =
        QJsonDocument(requestBody).toJson(QJsonDocument::Compact);

    qDebug() << "正在向 AI API 发送请求，角色：" << charId;

    QElapsedTimer timer;
    timer.start();

    // ==================== 6. 处理响应 ====================
    m_httpClient->post(
        QUrl(apiUrl), requestData, apiKey, timeoutMs,
        [this, charId, userText, fallbackOnError, timer](
            bool transportOk, const QByteArray &responseData, const QString &transportError) {

            m_isRequesting[charId] = false;

            // 失败时把刚追加的用户消息从历史里撤掉，避免不完整上下文残留
            auto rollbackUserMessage = [this, charId, userText]() {
                QJsonArray history = m_chatHistories.value(charId);
                const QJsonObject last = history.isEmpty()
                                             ? QJsonObject()
                                             : history.last().toObject();

                if (last.value("role").toString() == "user"
                    && last.value("content").toString() == userText) {

                    history.removeLast();
                    m_chatHistories.insert(charId, history);
                }
            };

            auto fail = [&](const QString &reason) {
                qDebug() << "AI 请求失败：" << reason
                         << "耗时" << timer.elapsed() << "ms";
                rollbackUserMessage();
                if (fallbackOnError) {
                    useLocalFallbackReply(charId);
                } else if (m_chatDialog->getCurrentCharId() == charId) {
                    m_chatDialog->setLoading(false);
                }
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

                fail("返回 JSON 解析失败：" + parseError.errorString());
                return;
            }

            const QJsonObject responseObject = responseDocument.object();

            if (responseObject.contains("error")) {
                fail(responseObject.value("error").toObject().value("message").toString());
                return;
            }

            const QJsonArray choices = responseObject.value("choices").toArray();
            if (choices.isEmpty() || !choices.first().isObject()) {
                fail("返回中没有有效 choices");
                return;
            }

            const QString aiReply =
                choices.first().toObject().value("message").toObject()
                    .value("content").toString().trimmed();

            if (aiReply.isEmpty()) {
                fail("返回内容为空");
                return;
            }

            // 成功：把回复写回历史
            QJsonObject assistantMessage;
            assistantMessage.insert("role", "assistant");
            assistantMessage.insert("content", aiReply);
            m_chatHistories[charId].append(assistantMessage);

            qDebug() << "AI 回复成功，角色：" << charId
                     << "耗时" << timer.elapsed() << "ms" << "内容：" << aiReply;

            if (m_chatDialog->getCurrentCharId() == charId) {
                if (m_chatDialog->isVisible()) {
                    // 署名从 characters.json 动态取，不再是写死的“赫敏”
                    m_chatDialog->appendMessage(GameData::instance().getCharacterName(charId),
                                                aiReply);
                }
                m_chatDialog->setLoading(false);
            }
        });
}


// ==================== 本地兜底回复（接口不可用时使用） ====================
void MainWindow::useLocalFallbackReply(const QString &charId)
{
    QString replySender = GameData::instance().getCharacterName(charId);
    QString replyText = GameData::instance().getRandomOpener(charId);

    if (replyText.isEmpty()) {
        replyText = "我听到了。";
    }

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
        GameData::instance().saveToDisk();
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
    GameData::instance().saveToDisk();

    hideAllPages();

    m_storyPage->setNode(nodeId);
    m_storyPage->show();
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
        GameData::instance().saveToDisk();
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