
#include "chatdialog.h"

#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QLineEdit>
#include <QWidget>
#include <QPixmap>
#include <QScrollBar>

ChatDialog::ChatDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("聊天详情");
    setFixedSize(480, 800);

    // 背景图片
    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);
    m_backgroundLabel->setPixmap(
        QPixmap(":/images/assets/images/reference/ref_chat_hermione_v1.png")
            .scaled(480, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        );
    m_backgroundLabel->setScaledContents(true);

    // 返回按钮
    m_backButton = new QPushButton("返回", this);
    m_backButton->setGeometry(16, 16, 40, 40);
    m_backButton->setStyleSheet(
        "QPushButton {"
        "background-color: rgba(255, 0, 0, 80);"
        "border: 1px solid rgba(255, 255, 255, 120);"
        "color: white;"
        "}"
        "QPushButton:hover {"
        "background-color: rgba(255, 0, 0, 130);"
        "}"
        );
    m_backButton->setAutoDefault(false);
    m_backButton->setDefault(false);

    // 聊天记录滚动区域
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setGeometry(24, 96, 432, 608);
    m_scrollArea->setWidgetResizable(false);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setStyleSheet(
        "QScrollArea {"
        "background: transparent;"
        "border: none;"
        "}"
        "QScrollArea > QWidget > QWidget {"
        "background: transparent;"
        "}"
        );

    // 聊天内容区域
    m_contentWidget = new QWidget();
    m_contentWidget->setGeometry(0, 0, 432, 608);
    m_contentWidget->setStyleSheet("background: transparent;");
    m_scrollArea->setWidget(m_contentWidget);

    // 输入框
    m_messageInput = new QLineEdit(this);
    m_messageInput->setGeometry(40, 728, 320, 36);
    m_messageInput->setPlaceholderText("输入消息...");
    m_messageInput->setStyleSheet(
        "QLineEdit {"
        "background-color: rgba(255, 255, 255, 210);"
        "border: 1px solid rgba(100, 100, 100, 150);"
        "border-radius: 5px;"
        "padding-left: 8px;"
        "color: black;"
        "}"
        );

    // 发送按钮
    m_sendButton = new QPushButton("发送", this);
    m_sendButton->setGeometry(384, 724, 40, 40);
    m_sendButton->setStyleSheet(
        "QPushButton {"
        "background-color: rgba(255, 0, 0, 80);"
        "border: 1px solid rgba(255, 255, 255, 120);"
        "color: white;"
        "}"
        "QPushButton:hover {"
        "background-color: rgba(255, 0, 0, 130);"
        "}"
        );
    m_sendButton->setAutoDefault(false);
    m_sendButton->setDefault(false);

    // 返回按钮
    connect(m_backButton, &QPushButton::clicked,
            this, &ChatDialog::requestBack);

    // 发送按钮
    connect(m_sendButton, &QPushButton::clicked, this, [this]() {
        QString text = m_messageInput->text().trimmed();

        if (text.isEmpty())
            return;

        emit sendMessage(text);
        m_messageInput->clear();
    });

    // 回车发送
    connect(m_messageInput, &QLineEdit::returnPressed,
            m_sendButton, &QPushButton::click);
}

void ChatDialog::appendMessage(const QString& sender, const QString& text)
{
    QLabel *messageLabel = new QLabel(m_contentWidget);

    QString messageText = sender + "：\n" + text;
    messageLabel->setText(messageText);
    messageLabel->setWordWrap(true);
    messageLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    messageLabel->setFixedWidth(416);
    messageLabel->setMargin(10);
    messageLabel->adjustSize();
    messageLabel->setFixedWidth(416);
    messageLabel->adjustSize();

    // 根据发送者设置不同背景
    if (sender == "我") {
        messageLabel->setStyleSheet(
            "QLabel {"
            "background-color: rgba(255, 255, 255, 220);"
            "border-radius: 8px;"
            "padding: 6px;"
            "color: black;"
            "}"
            );
    } else {
        messageLabel->setStyleSheet(
            "QLabel {"
            "background-color: rgba(210, 240, 210, 220);"
            "border-radius: 8px;"
            "padding: 6px;"
            "color: black;"
            "}"
            );
    }

    messageLabel->move(8, m_currentY);
    messageLabel->show();

    m_currentY += messageLabel->height() + 12;

    // 更新聊天内容区域高度
    int contentHeight = qMax(608, m_currentY + 10);
    m_contentWidget->resize(432, contentHeight);

    // 滚动到底部
    m_scrollArea->verticalScrollBar()->setValue(
        m_scrollArea->verticalScrollBar()->maximum()
        );
}
