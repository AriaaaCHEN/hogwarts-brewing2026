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
    ChatDialog *m_chatDialog = nullptr;
    MenuDialog *m_menuDialog;
    TaskDialog *m_taskDialog;

    // ==================== AI 聊天 API ====================

    // 方舟接口 HTTPS 客户端；每个请求由客户端内部独立管理状态。
    ArkHttpClient *m_httpClient;

    // 每个角色独立的聊天历史。
    // 历史同时保存到用户数据目录，程序重启后可以继续使用。
    QMap<QString, QJsonArray> m_chatHistories;

    // 每个角色的请求进行标记，防止同一角色重复发送。
    // 不同角色可以同时请求，由 ArkHttpClient 分别管理请求状态。
    QMap<QString, bool> m_isRequesting;

    // 新游戏时递增，用于忽略旧游戏尚未结束的网络回调。
    int m_chatHistoryGeneration = 0;

    // 每个角色独立的会话版本号：restoreHistory=false 开始新对话时递增，
    // 旧会话尚未返回的请求回调会因版本不匹配被丢弃。
    QMap<QString, int> m_chatSessionGenerations;

    // 请求失败时聊天窗口不在前台，先记下角色，下次打开该角色补一次提示。
    QMap<QString, bool> m_chatPendingFailure;

    // 聊天历史写盘失败过，等聊天窗口下次出现时补一条提示。
    // 只提示一次，避免每次保存失败都刷屏。
    bool m_chatSaveFailurePending = false;
    // 当前这一段连续写盘故障是否已经提示过；成功写盘后清零，
    // 这样下一次新的故障还能再提示一次。
    bool m_chatSaveFailureNotified = false;

    void loadChatHistories();
    bool saveChatHistories();

    // 聊天历史写盘失败时，如果聊天窗口正开着就立刻补一条提示；
    // 窗口没开则保留标记，等下次打开再显示。同一段连续故障只提示一次。
    void notifyChatSaveFailureIfVisible();
    void ensureChatHistoryInitialized(const QString &charId);
    void trimChatHistory(QJsonArray &history, int historyLimit) const;

    // 发送 OpenAI 兼容格式的 API 请求。
    void sendChatApiRequest(const QString &charId,
                            const QString &userText);

    // 请求失败/未配置时的本地兜底回复。
    void useLocalFallbackReply(const QString &charId);

    // 关闭本地兜底时，在聊天窗口给玩家一条可见的失败提示。
    void showChatFailureNotice(const QString &charId, const QString &reason);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif // MAINWINDOW_H
