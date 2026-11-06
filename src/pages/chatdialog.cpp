#include "chatdialog.h"

#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QLineEdit>
#include <QWidget>
#include <QPixmap>
#include <QScrollBar>
#include <QFrame>
#include <QFontMetrics>
#include <QTimer>
#include <QDebug>
#include <QSizePolicy>

ChatDialog::ChatDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("聊天详情");
    setFixedSize(480, 800);

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);

    m_backgroundLabel->setPixmap(
        QPixmap(":/images/assets/images/reference/ref_chat_hermione_v1.png")
            .scaled(480, 800,
                    Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation)
        );

    m_backgroundLabel->setScaledContents(true);

    // ==================== 返回按钮 ====================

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

    // ==================== 聊天记录滚动区域 ====================

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setGeometry(24, 96, 432, 608);

    // 允许内部控件根据滚动区域自动调整大小
    m_scrollArea->setWidgetResizable(true);

    // 启用垂直滚动条
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    // 不需要水平滚动条
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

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

    // ==================== 聊天内容区域 ====================

    m_contentWidget = new QWidget();

    m_contentWidget->setStyleSheet(
        "background: transparent;"
        );

    m_contentWidget->setMinimumHeight(608);

    m_scrollArea->setWidget(m_contentWidget);

    // ==================== 输入框 ====================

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

    // ==================== 发送按钮 ====================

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

    // ==================== 信号槽连接 ====================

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


// ==================== 设置当前聊天角色 ====================

void ChatDialog::setCharacter(const QString &charId)
{
    m_currentCharId = charId;

    // 清空之前的聊天记录
    const QList<QLabel *> oldMessages =
        m_contentWidget->findChildren<QLabel *>(
            QString(),
            Qt::FindDirectChildrenOnly
            );

    for (QLabel *label : oldMessages) {
        delete label;
    }

    // 重置聊天内容高度
    m_currentY = 10;

    m_contentWidget->setMinimumHeight(608);

    // 默认使用角色 ID 作为名称
    QString characterName = charId;
    QString greeting = "你好，很高兴见到你。";

    // 根据角色 ID 设置对应的名称和开场白
    if (charId == "harry") {
        characterName = "哈利";
        greeting = "你好！最近怎么样？";
    } else if (charId == "hermione") {
        characterName = "赫敏";
        greeting = "你好！有什么事情想和我讨论吗？";
    } else if (charId == "ron") {
        characterName = "罗恩";
        greeting = "嘿！最近有什么新鲜事吗？";
    } else if (charId == "draco") {
        characterName = "德拉科";
        greeting = "有什么事？";
    } else if (charId == "hagrid") {
        characterName = "海格";
        greeting = "很高兴见到你，小家伙。";
    } else if (charId == "house_friend") {
        characterName = "学院伙伴";
        greeting = "终于见到同院的朋友了，今天过得怎么样？";
    }

    qDebug() << "加载聊天角色：" << characterName << " ID:" << m_currentCharId;

    // 插入当前角色的第一条消息
    appendMessage(characterName, greeting);
}

// ==================== 获取当前聊天角色 ID ====================

QString ChatDialog::getCurrentCharId() const
{
    return m_currentCharId;
}


// ==================== 追加聊天消息 ====================

void ChatDialog::appendMessage(const QString &sender, const QString &text)
{
    if (!m_contentWidget || !m_scrollArea)
        return;

    QLabel *messageLabel = new QLabel(m_contentWidget);

    const QString messageText = sender + "：\n" + text;

    messageLabel->setText(messageText);
    messageLabel->setWordWrap(true);
    messageLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // 气泡宽度适当限制，避免占满整行
    const int bubbleWidth = 360;

    messageLabel->setFixedWidth(bubbleWidth);
    messageLabel->setMargin(8);

    messageLabel->setSizePolicy(
        QSizePolicy::Fixed,
        QSizePolicy::Fixed
        );

    // 根据文字实际长度计算气泡高度
    QFontMetrics fontMetrics(messageLabel->font());

    const int textWidth = bubbleWidth - 28;

    QRect textRect = fontMetrics.boundingRect(
        QRect(0, 0, textWidth, 10000),
        Qt::TextWordWrap,
        messageText
        );

    const int bubbleHeight = qMax(60, textRect.height() + 28);

    messageLabel->setFixedHeight(bubbleHeight);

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

    // 自己发送的消息靠右，对方消息靠左
    int messageX = 8;

    if (sender == "我") {
        messageX = 432 - bubbleWidth - 8;
    }

    messageLabel->setGeometry(
        messageX,
        m_currentY,
        bubbleWidth,
        bubbleHeight
        );

    messageLabel->show();

    // 更新下一条消息的位置
    m_currentY += bubbleHeight + 12;

    // 更新聊天内容区域高度
    const int contentHeight = qMax(608, m_currentY + 10);

    m_contentWidget->setMinimumHeight(contentHeight);

    // 延迟到下一轮事件循环再滚动，确保滚动区域已经完成尺寸更新
    QTimer::singleShot(0, this, [this]() {

        if (!m_scrollArea)
            return;

        QScrollBar *scrollBar =
            m_scrollArea->verticalScrollBar();

        if (scrollBar) {
            scrollBar->setValue(scrollBar->maximum());
        }
    });
}