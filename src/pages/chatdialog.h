
#ifndef CHATDIALOG_H
#define CHATDIALOG_H

#include <QDialog>
#include <QString>
#include <QJsonArray>

class QLabel;
class QPushButton;
class QScrollArea;
class QLineEdit;
class QWidget;

class ChatDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ChatDialog(QWidget *parent = nullptr);

    // 设置当前聊天角色
    void setCharacter(const QString &charId);

    // 获取当前聊天角色 ID
    QString getCurrentCharId() const;

    // 获取 setCharacter() 本次显示的开场白，供 MainWindow 同步到 API 上下文。
    QString getCurrentGreeting() const;

    // 追加一条聊天消息
    void appendMessage(const QString &sender, const QString &text);

    // 追加一条界面提示（如请求失败），不写入聊天历史
    void appendNotice(const QString &text);

    // 按已有对话历史重绘消息列表（system 消息会被跳过）
    void setHistory(const QJsonArray &history);

    // 设置聊天请求加载状态
    void setLoading(bool isLoading);

signals:
    void requestBack();
    void sendMessage(const QString &text);

private:
    QLabel *m_backgroundLabel;
    QPushButton *m_backButton;
    QScrollArea *m_scrollArea;
    QWidget *m_contentWidget;
    QLineEdit *m_messageInput;
    QPushButton *m_sendButton;
    QLabel *m_loadingLabel;

    QString m_currentCharId;
    QString m_currentGreeting;

    // 当前角色显示名（用于消息署名）
    QString m_characterName = "对方";

    int m_currentY = 10;

    void appendBubble(const QString &sender,
                      const QString &text,
                      const QString &styleSheet);
};

#endif
