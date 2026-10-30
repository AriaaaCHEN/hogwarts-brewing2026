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
    m_closeButton(nullptr),
    m_scrollArea(nullptr),
    m_contentWidget(nullptr),
    m_messageInput(nullptr),
    m_sendButton(nullptr)
{
    // ==================== 窗口设置 ====================

    setFixedSize(600, 800);

    // 设置无边框窗口
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 600, 800);

    QPixmap backgroundPixmap(
        ":/images/assets/images/reference/ref_chat_hermione_v1.png"
        );

    if (!backgroundPixmap.isNull()) {

        // 按比例放大，保证图片能够覆盖整个窗口
        QPixmap scaledPixmap = backgroundPixmap.scaled(
            600,
            800,
            Qt::KeepAspectRatioByExpanding,
            Qt::SmoothTransformation
            );

        // 从图片中心裁切出 600x800 的区域
        int x = (scaledPixmap.width() - 600) / 2;
        int y = (scaledPixmap.height() - 800) / 2;

        QPixmap croppedPixmap = scaledPixmap.copy(
            x,
            y,
            600,
            800
            );

        m_backgroundLabel->setPixmap(croppedPixmap);
    }

    m_backgroundLabel->lower();

    // ==================== 左上角返回按钮 ====================

    m_backButton = new QPushButton(this);
    m_backButton->setGeometry(20, 20, 60, 60);
    m_backButton->setStyleSheet(debugButtonStyle);
    m_backButton->setAutoDefault(false);
    m_backButton->setDefault(false);

    // ==================== 右上角关闭按钮 ====================

    m_closeButton = new QPushButton("X", this);
    m_closeButton->setGeometry(540, 20, 40, 40);
    m_closeButton->setStyleSheet(
        "QPushButton {"
        "    background: rgba(0,0,0,150);"
        "    color: white;"
        "    border-radius: 20px;"
        "    font-size: 20px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background: rgba(255,0,0,150);"
        "}"
        );
    m_closeButton->setAutoDefault(false);
    m_closeButton->setDefault(false);

    // ==================== 聊天记录滚动区域 ====================

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setGeometry(50, 130, 500, 550);

    // 设置滚动区域背景透明、无边框
    m_scrollArea->setStyleSheet(
        "background: transparent;"
        "border: none;"
        );

    // 设置滚动区域视口背景透明
    m_scrollArea->viewport()->setStyleSheet(
        "background: transparent;"
        );

    // 创建聊天记录内容容器
    m_contentWidget = new QWidget();

    // 设置内容容器初始尺寸
    m_contentWidget->setFixedSize(500, 550);

    // 设置内容容器背景透明
    m_contentWidget->setStyleSheet(
        "background: transparent;"
        );

    // 将内容容器放入滚动区域
    m_scrollArea->setWidget(m_contentWidget);

    // 不自动调整内容容器大小
    m_scrollArea->setWidgetResizable(false);

    // ==================== 底部消息输入框 ====================

    m_messageInput = new QLineEdit(this);
    m_messageInput->setGeometry(70, 710, 380, 45);

    m_messageInput->setStyleSheet(
        "QLineEdit {"
        "    background: transparent;"
        "    border: none;"
        "    color: #4A2E15;"
        "}"
        );

    m_messageInput->setPlaceholderText("输入消息...");

    // ==================== 发送按钮 ====================

    m_sendButton = new QPushButton(this);
    m_sendButton->setGeometry(470, 705, 50, 50);
    m_sendButton->setStyleSheet(debugButtonStyle);
    m_sendButton->setAutoDefault(false);
    m_sendButton->setDefault(false);

    // ==================== 信号连接 ====================

    // 点击左上角返回按钮，发出返回请求
    connect(m_backButton, &QPushButton::clicked,
            this, &ChatDialog::requestBack);

    // 点击右上角关闭按钮，发出返回请求
    connect(m_closeButton, &QPushButton::clicked,
            this, &ChatDialog::requestBack);

    // 点击发送按钮，获取输入内容并向外发送
    connect(m_sendButton, &QPushButton::clicked,
            this, [this]() {

                // 获取输入框中的消息
                QString text = m_messageInput->text();

                // 输入内容为空时不发送
                if (text.trimmed().isEmpty()) {
                    return;
                }

                // 向外发送消息
                emit sendMessage(text);

                // 清空输入框
                m_messageInput->clear();
            });
}

// ==================== 添加聊天消息 ====================

void ChatDialog::appendMessage(const QString& sender, const QString& text)
{
    // 创建消息标签
    QLabel *messageLabel = new QLabel(
        sender + ": " + text,
        m_contentWidget
        );

    // 设置消息自动换行
    messageLabel->setWordWrap(true);

    // 设置消息宽度
    messageLabel->setFixedWidth(460);

    // 根据发送者设置不同的背景颜色
    if (sender == "我") {

        // 玩家消息：白色背景
        messageLabel->setStyleSheet(
            "QLabel {"
            "    background-color: white;"
            "    color: #4A2E15;"
            "    border-radius: 8px;"
            "    padding: 8px;"
            "}"
            );

    } else {

        // AI 消息：淡绿色背景
        messageLabel->setStyleSheet(
            "QLabel {"
            "    background-color: #DDF0D8;"
            "    color: #29452A;"
            "    border-radius: 8px;"
            "    padding: 8px;"
            "}"
            );
    }

    // 根据文字内容调整标签尺寸
    messageLabel->adjustSize();

    // 获取消息标签需要的高度
    int messageHeight = messageLabel->sizeHint().height();

    // 设置消息标签的位置和尺寸
    messageLabel->setGeometry(
        10,
        m_currentY,
        460,
        messageHeight
        );

    // 显示消息
    messageLabel->show();

    // 更新下一条消息的 Y 坐标
    m_currentY += messageHeight + 10;

    // 根据消息数量动态调整内容容器高度
    m_contentWidget->setFixedHeight(
        qMax(550, m_currentY)
        );

    // 将滚动条移动到最底部
    m_scrollArea->verticalScrollBar()->setValue(
        m_scrollArea->verticalScrollBar()->maximum()
        );
}