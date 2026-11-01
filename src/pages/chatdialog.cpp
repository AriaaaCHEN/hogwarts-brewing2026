#include "chatdialog.h"

#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QLineEdit>
#include <QWidget>
#include <QPixmap>
#include <QScrollBar>

// 半透明红色调试按钮样式
static const QString debugButtonStyle =
    "QPushButton {"
    "    background: rgba(255, 0, 0, 100);"
    "    border: 1px solid red;"
    "}";

ChatDialog::ChatDialog(QWidget *parent)
    : QDialog(parent),
    m_backgroundLabel(nullptr),
    m_backButton(nullptr),
    m_scrollArea(nullptr),
    m_contentWidget(nullptr),
    m_messageInput(nullptr),
    m_sendButton(nullptr)
{
    // 拉长为 600x800
    setFixedSize(600, 800);
    setWindowTitle("聊天详情");

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 600, 800);

    QPixmap backgroundPixmap(":/images/assets/images/reference/ref_chat_hermione_v1.png");

    if (!backgroundPixmap.isNull()) {
        m_backgroundLabel->setPixmap(
            backgroundPixmap.scaled(600, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            );
    }

    m_backgroundLabel->lower();

    // ==================== 左上角返回按钮 ====================

    m_backButton = new QPushButton(this);
    m_backButton->setGeometry(20, 20, 50, 50);
    m_backButton->setStyleSheet(debugButtonStyle);
    m_backButton->setAutoDefault(false);
    m_backButton->setDefault(false);

    // ==================== 聊天记录滚动区域 ====================

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setGeometry(30, 100, 540, 580); // 适配 600x800
    m_scrollArea->setStyleSheet("background: transparent; border: none;");
    m_scrollArea->viewport()->setStyleSheet("background: transparent;");

    m_contentWidget = new QWidget();
    m_contentWidget->setFixedSize(540, 580);
    m_contentWidget->setStyleSheet("background: transparent;");
    m_scrollArea->setWidget(m_contentWidget);
    m_scrollArea->setWidgetResizable(false);

    // ==================== 底部消息输入框 ====================

    m_messageInput = new QLineEdit(this);
    m_messageInput->setGeometry(50, 710, 400, 45);
    m_messageInput->setStyleSheet(
        "QLineEdit { background: transparent; border: none; color: #4A2E15; font-size: 14px; }"
        );
    m_messageInput->setPlaceholderText("输入消息...");

    // ==================== 发送按钮 ====================

    m_sendButton = new QPushButton(this);
    m_sendButton->setGeometry(480, 705, 50, 50);
    m_sendButton->setStyleSheet(debugButtonStyle);
    m_sendButton->setAutoDefault(false);
    m_sendButton->setDefault(false);

    // ==================== 信号连接 ====================

    // 点击左上角返回按钮，退出弹窗（回到列表页）
    connect(m_backButton, &QPushButton::clicked, this, &ChatDialog::requestBack);

    // 点击发送按钮
    connect(m_sendButton, &QPushButton::clicked, this, [this]() {
        QString text = m_messageInput->text();
        if (text.trimmed().isEmpty()) return;
        emit sendMessage(text);
        m_messageInput->clear();
    });
}

// ==================== 添加聊天消息 ====================

void ChatDialog::appendMessage(const QString& sender, const QString& text)
{
    QLabel *messageLabel = new QLabel(sender + ": " + text, m_contentWidget);
    messageLabel->setWordWrap(true);
    messageLabel->setFixedWidth(480); // 加宽以适应 540 的滚动区

    if (sender == "我") {
        messageLabel->setStyleSheet("QLabel { background-color: white; color: #4A2E15; border-radius: 8px; padding: 8px; }");
    } else {
        messageLabel->setStyleSheet("QLabel { background-color: #DDF0D8; color: #29452A; border-radius: 8px; padding: 8px; }");
    }

    messageLabel->adjustSize();
    int messageHeight = messageLabel->sizeHint().height();

    messageLabel->setGeometry(10, m_currentY, 520, messageHeight);
    messageLabel->show();

    m_currentY += messageHeight + 10;
    m_contentWidget->setFixedHeight(qMax(580, m_currentY));

    m_scrollArea->verticalScrollBar()->setValue(m_scrollArea->verticalScrollBar()->maximum());
}