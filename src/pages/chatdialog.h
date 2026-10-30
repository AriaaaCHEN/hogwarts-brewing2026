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

    void appendMessage(const QString& sender, const QString& text);

signals:
    void requestBack();
    void sendMessage(const QString& text);

private:
    QLabel *m_backgroundLabel;
    QPushButton *m_backButton;
    QPushButton *m_closeButton;
    QScrollArea *m_scrollArea;
    QWidget *m_contentWidget;
    QLineEdit *m_messageInput;
    QPushButton *m_sendButton;

    int m_currentY = 10;
};

#endif