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
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRandomGenerator>
#include <QList>

ChatDialog::ChatDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("聊天详情");
    setFixedSize(480, 800);

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);

    // 默认背景使用赫敏背景
    QPixmap defaultBackground(
        ":/images/assets/images/reference/ref_chat_hermione_v1.png"
        );

    if (!defaultBackground.isNull()) {
        m_backgroundLabel->setPixmap(
            defaultBackground.scaled(
                480,
                800,
                Qt::IgnoreAspectRatio,
                Qt::SmoothTransformation
                )
            );
    }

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

    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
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

    connect(
        m_backButton,
        &QPushButton::clicked,
        this,
        &ChatDialog::requestBack
        );

    connect(m_sendButton, &QPushButton::clicked, this, [this]() {

        QString text = m_messageInput->text().trimmed();

        if (text.isEmpty()) {
            return;
        }

        emit sendMessage(text);

        m_messageInput->clear();
    });

    connect(
        m_messageInput,
        &QLineEdit::returnPressed,
        m_sendButton,
        &QPushButton::click
        );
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

    // 默认名称和开场白
    QString characterName = charId;
    QString greeting = "你好，很高兴见到你。";

    // ==================== 读取角色 JSON ====================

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

                if (character.value("id").toString() != charId) {
                    continue;
                }

                // 读取角色名称
                QString jsonName =
                    character.value("name").toString();

                if (!jsonName.isEmpty()) {
                    characterName = jsonName;
                }

                // 从 openers 中随机选择一句开场白
                QJsonArray openers =
                    character.value("openers").toArray();

                if (!openers.isEmpty()) {

                    int randomIndex =
                        QRandomGenerator::global()->bounded(
                            openers.size()
                            );

                    QString randomGreeting =
                        openers.at(randomIndex).toString();

                    if (!randomGreeting.isEmpty()) {
                        greeting = randomGreeting;
                    }
                }

                break;
            }

        } else {
            qDebug() << "characters.json 解析失败："
                     << parseError.errorString();
        }

    } else {
        qDebug() << "无法打开 characters.json";
    }

    // ==================== 更换角色背景图片 ====================

    QString backgroundPath =
        QString(":/images/assets/images/reference/ref_chat_%1_v1.png")
            .arg(charId);

    QPixmap characterBackground(backgroundPath);

    // 只有成功加载新背景时才替换
    // 如果失败，保留构造函数中设置的默认背景
    if (!characterBackground.isNull()) {

        m_backgroundLabel->setPixmap(
            characterBackground.scaled(
                480,
                800,
                Qt::IgnoreAspectRatio,
                Qt::SmoothTransformation
                )
            );

    } else {
        qDebug() << "角色背景图片加载失败：" << backgroundPath;
    }

    qDebug() << "加载聊天角色："
             << characterName
             << "ID:"
             << m_currentCharId;

    // 插入当前角色的第一条消息
    appendMessage(characterName, greeting);
}


// ==================== 获取当前聊天角色 ID ====================

QString ChatDialog::getCurrentCharId() const
{
    return m_currentCharId;
}


// ==================== 追加聊天消息 ====================

void ChatDialog::appendMessage(
    const QString &sender,
    const QString &text
    )
{
    if (!m_contentWidget || !m_scrollArea) {
        return;
    }

    QLabel *messageLabel = new QLabel(m_contentWidget);

    const QString messageText = sender + "：\n" + text;

    messageLabel->setText(messageText);
    messageLabel->setWordWrap(true);
    messageLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // 气泡宽度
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

    const int bubbleHeight =
        qMax(60, textRect.height() + 28);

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
    const int contentHeight =
        qMax(608, m_currentY + 10);

    m_contentWidget->setMinimumHeight(contentHeight);

    // 延迟到下一轮事件循环再滚动
    QTimer::singleShot(0, this, [this]() {

        if (!m_scrollArea) {
            return;
        }

        QScrollBar *scrollBar =
            m_scrollArea->verticalScrollBar();

        if (scrollBar) {
            scrollBar->setValue(scrollBar->maximum());
        }
    });
}