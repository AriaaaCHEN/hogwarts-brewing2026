
#ifndef CHATDIALOG_H
#define CHATDIALOG_H

#include <QDialog>
#include <QString>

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

    // 追加一条聊天消息
    void appendMessage(const QString &sender, const QString &text);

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

    QString m_currentCharId;

    int m_currentY = 10;
};

#endif
