
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QCloseEvent>
#include <QMap>
#include <QJsonArray>

class TitlePage;
class SortingPage;
class SortingHatPage;
class StoryPage;
class BrewingPage;
class DialogPage;

class ChatListPage;
class ChatDialog;
class MenuDialog;
class TaskDialog;

class QNetworkAccessManager;
class ArkHttpClient;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void showTitle();
    void showSorting();
    void showStory(const QString& nodeId);
    void showBrewing(int taskId);
    void showDialog(const QString& charId);
    void continueGame();

private:
    // 隐藏所有游戏页面
    void hideAllPages();

    // 六个独立游戏页面
    TitlePage *m_titlePage;
    SortingPage *m_sortingPage;
    SortingHatPage *m_sortingHatPage;
    StoryPage *m_storyPage;
    BrewingPage *m_brewingPage;
    DialogPage *m_dialogPage;

    // 弹窗
    ChatListPage *m_chatListPage;
    ChatDialog *m_chatDialog;
    MenuDialog *m_menuDialog;
    TaskDialog *m_taskDialog;

    // ==================== AI 聊天 API ====================

    // 网络请求管理器
    QNetworkAccessManager *m_networkManager;

    // 面向方舟接口的 HTTPS 客户端（只走 IPv4，规避 IPv6 无出口时长时间等待）
    ArkHttpClient *m_httpClient;

    // 每个角色独立的聊天历史
    QMap<QString, QJsonArray> m_chatHistories;

    // 每个角色的请求进行标记，防止连点导致历史错乱
    QMap<QString, bool> m_isRequesting;

    // 发送 OpenAI 兼容格式的 API 请求
    void sendChatApiRequest(
        const QString &charId,
        const QString &userText
        );

    // 请求失败/未配置时的本地兜底回复
    void useLocalFallbackReply(const QString &charId);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif
