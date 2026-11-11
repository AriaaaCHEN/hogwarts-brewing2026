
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

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>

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


// ==================== 从 JSON 读取角色聊天数据 ====================

namespace
{

bool loadCharacterChatData(
    const QString &charId,
    QString &characterName,
    QString &replyText
    )
{
    QFile file(":/assets/data/characters.json");

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "无法打开 characters.json";
        return false;
    }

    QJsonParseError parseError;

    QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    file.close();

    if (parseError.error != QJsonParseError::NoError
        || !document.isObject()) {

        qDebug() << "characters.json 解析失败："
                 << parseError.errorString();

        return false;
    }

    QJsonArray characters =
        document.object().value("characters").toArray();

    for (const QJsonValue &value : characters) {

        if (!value.isObject()) {
            continue;
        }

        QJsonObject character = value.toObject();

        if (character.value("id").toString() != charId) {
            continue;
        }

        // 读取角色名称
        QString name = character.value("name").toString();

        if (!name.isEmpty()) {
            characterName = name;
        }

        // 从 openers 中随机选择一句回复
        QJsonArray openers =
            character.value("openers").toArray();

        if (!openers.isEmpty()) {

            int randomIndex =
                QRandomGenerator::global()->bounded(
                    static_cast<int>(openers.size())
                    );

            QString randomReply =
                openers.at(randomIndex).toString();

            if (!randomReply.isEmpty()) {
                replyText = randomReply;
            }
        }

        return true;
    }

    qDebug() << "characters.json 中没有找到角色：" << charId;

    return false;
}

}


// ==================== MainWindow 构造函数 ====================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_networkManager(new QNetworkAccessManager(this))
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
            [this](int taskId, int stars) {

                GameData::instance().save().stars += stars;
                GameData::instance().save().currentTaskStars = 3;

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
        else if (currentNode == "hermione_meet_4") {

            showStory("unlock_hint_hermione");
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

        // 在打开列表前刷新动态按钮
        m_chatListPage->refreshList();

        QPoint globalPos =
            m_brewingPage->mapToGlobal(
                m_brewingPage->rect().center()
                );

        QPoint dialogPos =
            globalPos - m_chatListPage->rect().center();

        m_chatListPage->move(dialogPos);
        m_chatListPage->open();
    });

    connect(
        m_chatListPage,
        &ChatListPage::requestBack,
        this,
        [this]() {

            m_chatListPage->accept();
        }
        );

    connect(m_chatListPage, &ChatListPage::characterSelected, this,
            [this](const QString &charId) {

                m_chatListPage->hide();

                // 设置当前聊天角色
                m_chatDialog->setCharacter(charId);

                // 如果当前角色正在等待请求，恢复其对应的加载状态
                // 这里先恢复普通状态，防止上一个角色的请求影响新角色
                m_chatDialog->setLoading(false);

                QPoint globalPos =
                    m_brewingPage->mapToGlobal(
                        m_brewingPage->rect().center()
                        );

                QPoint dialogPos =
                    globalPos - m_chatDialog->rect().center();

                m_chatDialog->move(dialogPos);
                m_chatDialog->open();
            });

    connect(m_chatDialog, &QDialog::finished, this,
            [this](int result) {

                Q_UNUSED(result);

                m_chatListPage->open();
            });

    connect(
        m_chatDialog,
        &ChatDialog::requestBack,
        this,
        [this]() {

            m_chatDialog->accept();
        }
        );

    // ==================== 聊天消息发送与自动回复 ====================

    connect(m_chatDialog, &ChatDialog::sendMessage, this,
            [this](const QString &text) {

                // 显示玩家发送的消息
                m_chatDialog->appendMessage("我", text);

                // 获取当前聊天角色 ID
                QString currentChatId =
                    m_chatDialog->getCurrentCharId();

                // ==================== 赫敏：API 聊天 ====================

                if (currentChatId == "hermione") {

                    sendChatApiRequest(
                        currentChatId,
                        text
                        );

                    return;
                }

                // ==================== 其他角色：本地假回复 ====================

                // 保留原来的 1 秒延迟
                QTimer::singleShot(1000, this,
                                   [this, currentChatId]() {

                                       // 防串台检查
                                       if (m_chatDialog->isVisible()
                                           && m_chatDialog->getCurrentCharId() == currentChatId) {

                                           QString replySender = "对方";
                                           QString replyText = "我听到了。";

                                           // 从 characters.json 读取角色名称和随机开场白
                                           loadCharacterChatData(
                                               currentChatId,
                                               replySender,
                                               replyText
                                               );

                                           // 显示角色回复
                                           m_chatDialog->appendMessage(
                                               replySender,
                                               replyText
                                               );
                                       }
                                   });
            });

    // ==========================================
    // 9. 接入菜单弹窗
    // ==========================================

    connect(m_brewingPage, &BrewingPage::navMenuClicked, this, [this]() {

        QPoint globalPos =
            m_brewingPage->mapToGlobal(
                m_brewingPage->rect().center()
                );

        QPoint dialogPos =
            globalPos - m_menuDialog->rect().center();

        m_menuDialog->move(dialogPos);
        m_menuDialog->exec();
    });

    // 菜单按钮逻辑

    connect(
        m_menuDialog,
        &MenuDialog::resumeClicked,
        m_menuDialog,
        &MenuDialog::accept
        );

    connect(m_menuDialog, &MenuDialog::newGameClicked, this, [this]() {

        m_menuDialog->accept();

        GameData::instance().resetSave();

        // 新游戏清空聊天历史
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

            QMessageBox::information(
                this,
                "保存成功",
                "游戏进度已成功保存！"
                );

        } else {

            QMessageBox::warning(
                this,
                "保存失败",
                "无法写入存档，请检查磁盘空间！"
                );
        }
    });

    connect(m_menuDialog, &MenuDialog::exitClicked, this, []() {

        QApplication::quit();
    });

    // ==========================================
    // 10. 接入任务弹窗
    // ==========================================

    connect(m_brewingPage, &BrewingPage::navTaskClicked, this, [this]() {

        int currentTask =
            GameData::instance().save().currentTask;

        m_taskDialog->updateTaskInfo(currentTask);

        QPoint globalPos =
            m_brewingPage->mapToGlobal(
                m_brewingPage->rect().center()
                );

        QPoint dialogPos =
            globalPos - m_taskDialog->rect().center();

        m_taskDialog->move(dialogPos);
        m_taskDialog->exec();
    });

    connect(
        m_taskDialog,
        &TaskDialog::resumeClicked,
        m_taskDialog,
        &TaskDialog::accept
        );

    // ==========================================
    // 11. 其他信号
    // ==========================================

    connect(
        m_brewingPage,
        &BrewingPage::requestBack,
        this,
        &MainWindow::showTitle
        );

    connect(m_brewingPage, &BrewingPage::potionBrewed, this,
            [this](const QString &recipeId, bool success) {

                Q_UNUSED(recipeId);

                if (!success) {

                    int task = GameData::instance().save().currentTask;

                    if (task == 0) {
                        showStory("hagrid_tut_fail");
                    }
                    else if (task == 1) {
                        showStory("fail_task1");
                    }
                    else if (task == 2) {
                        showStory("fail_task2");
                    }
                }
            });

    // ==========================================
    // 12. 显示第一个页面
    // ==========================================

    showTitle();
}


// ==================== OpenAI 兼容 API 请求 ====================

void MainWindow::sendChatApiRequest(
    const QString &charId,
    const QString &userText
    )
{
    // ==================== API 配置区 ====================

    QString apiUrl = "...";

    QString apiKey = "sk-xxxx";

    QString modelName = "...";

    // ==================== 初始化聊天历史 ====================

    // 每个角色只初始化一次 system 人设
    if (!m_chatHistories.contains(charId)) {

        QJsonArray history;

        QString persona;

        QFile file(":/assets/data/characters.json");

        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {

            QJsonParseError parseError;

            QJsonDocument document =
                QJsonDocument::fromJson(file.readAll(), &parseError);

            file.close();

            if (parseError.error == QJsonParseError::NoError
                && document.isObject()) {

                QJsonArray characters =
                    document.object().value("characters").toArray();

                for (const QJsonValue &value : characters) {

                    if (!value.isObject()) {
                        continue;
                    }

                    QJsonObject character = value.toObject();

                    if (character.value("id").toString() == charId) {

                        persona =
                            character.value("persona").toString();

                        break;
                    }
                }
            }
            else {

                qDebug() << "characters.json 解析失败："
                         << parseError.errorString();
            }
        }
        else {

            qDebug() << "无法打开 characters.json";
        }

        // 加入 system 人设
        QJsonObject systemMessage;

        systemMessage.insert("role", "system");

        if (persona.isEmpty()) {

            persona =
                "你是一名霍格沃茨的学生，请自然地与玩家交流。";
        }

        systemMessage.insert("content", persona);

        history.append(systemMessage);

        m_chatHistories.insert(charId, history);
    }

    // ==================== 保存玩家消息 ====================

    QJsonObject userMessage;

    userMessage.insert("role", "user");

    userMessage.insert("content", userText);

    m_chatHistories[charId].append(userMessage);

    // 开始加载状态
    if (m_chatDialog->getCurrentCharId() == charId) {
        m_chatDialog->setLoading(true);
    }

    // ==================== 本地假回复兜底 ====================

    auto useLocalReply = [this, charId]() {

        QString replySender = "对方";

        QString replyText = "我听到了。";

        // 使用原有函数读取本地随机回复
        loadCharacterChatData(
            charId,
            replySender,
            replyText
            );

        if (replyText.isEmpty()) {
            replyText = "我听到了。";
        }

        // 保存本地回复到历史记录
        QJsonObject assistantMessage;

        assistantMessage.insert("role", "assistant");

        assistantMessage.insert("content", replyText);

        m_chatHistories[charId].append(assistantMessage);

        // 防止切换角色后出现串台
        if (m_chatDialog->getCurrentCharId() == charId) {

            if (m_chatDialog->isVisible()) {

                m_chatDialog->appendMessage(
                    replySender,
                    replyText
                    );
            }

            m_chatDialog->setLoading(false);
        }
    };

    // ==================== 检查 API Key ====================

    // 没有真实 API Key 时，绝对不发送网络请求
    if (apiKey.contains("xxxx")) {

        qDebug() << "当前没有配置真实 API Key，使用本地假回复。";

        // 保留原来的 1 秒延迟
        QTimer::singleShot(1000, this, useLocalReply);

        return;
    }

    // ==================== 构建 POST 请求 ====================

    QNetworkRequest request{QUrl(apiUrl)};

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/json"
        );

    request.setRawHeader(
        "Authorization",
        QString("Bearer %1").arg(apiKey).toUtf8()
        );

    // 设置网络请求超时时间：30 秒
    request.setTransferTimeout(30000);

    // 构建请求 JSON
    QJsonObject requestBody;

    requestBody.insert("model", modelName);

    // 发送完整上下文
    requestBody.insert(
        "messages",
        m_chatHistories.value(charId)
        );

    requestBody.insert("temperature", 0.7);

    // 转换为 JSON 字节数据
    QJsonDocument requestDocument(requestBody);

    QByteArray requestData =
        requestDocument.toJson(QJsonDocument::Compact);

    qDebug() << "正在向 AI API 发送请求，角色：" << charId;

    // ==================== 发送异步网络请求 ====================

    QNetworkReply *reply = m_networkManager->post(
        request,
        requestData
        );

    // ==================== 处理服务器响应 ====================

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply, charId, useLocalReply]() {

            // 读取响应数据
            QByteArray responseData = reply->readAll();

            // 检查网络错误
            if (reply->error() != QNetworkReply::NoError) {

                qDebug() << "AI API 网络请求失败："
                         << reply->errorString();

                reply->deleteLater();

                // 网络失败，使用本地假回复
                useLocalReply();

                return;
            }

            // 解析 JSON
            QJsonParseError parseError;

            QJsonDocument responseDocument =
                QJsonDocument::fromJson(
                    responseData,
                    &parseError
                    );

            if (parseError.error != QJsonParseError::NoError
                || !responseDocument.isObject()) {

                qDebug() << "AI API 返回 JSON 解析失败："
                         << parseError.errorString();

                reply->deleteLater();

                useLocalReply();

                return;
            }

            QJsonObject responseObject =
                responseDocument.object();

            // 检查 API 是否返回错误
            if (responseObject.contains("error")) {

                QJsonObject errorObject =
                    responseObject.value("error").toObject();

                qDebug() << "AI API 返回错误："
                         << errorObject.value("message").toString();

                reply->deleteLater();

                useLocalReply();

                return;
            }

            // 获取 choices 数组
            QJsonArray choices =
                responseObject.value("choices").toArray();

            if (choices.isEmpty()
                || !choices.first().isObject()) {

                qDebug() << "AI API 没有返回有效 choices。";

                reply->deleteLater();

                useLocalReply();

                return;
            }

            // 获取 message 对象
            QJsonObject choiceObject =
                choices.first().toObject();

            QJsonObject messageObject =
                choiceObject.value("message").toObject();

            // 获取 assistant 回复
            QString aiReply =
                messageObject.value("content").toString().trimmed();

            if (aiReply.isEmpty()) {

                qDebug() << "AI API 返回内容为空。";

                reply->deleteLater();

                useLocalReply();

                return;
            }

            reply->deleteLater();

            // ==================== 保存 AI 回复 ====================

            QJsonObject assistantMessage;

            assistantMessage.insert("role", "assistant");

            assistantMessage.insert("content", aiReply);

            m_chatHistories[charId].append(assistantMessage);

            qDebug() << "AI 回复成功，角色：" << charId;

            // ==================== 更新聊天界面 ====================

            // 防止切换角色后出现串台
            if (m_chatDialog->getCurrentCharId() == charId) {

                if (m_chatDialog->isVisible()) {

                    m_chatDialog->appendMessage(
                        "赫敏",
                        aiReply
                        );
                }

                m_chatDialog->setLoading(false);
            }
        }
        );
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
