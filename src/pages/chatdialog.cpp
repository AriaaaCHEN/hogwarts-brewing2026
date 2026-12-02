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
#include <QPair>

ChatDialog::ChatDialog(QWidget *parent)
    : QDialog(parent)
{
    // 恢复系统自带的标题栏和关闭按钮
    setWindowTitle("聊天详情");
    setFixedSize(480, 800);

    // ==================== 背景图片 ====================
    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);
    QPixmap defaultBackground(":/assets/images/chat/bg_chat_hermione.png");
    if (!defaultBackground.isNull()) {
        m_backgroundLabel->setPixmap(defaultBackground.scaled(480, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }
    m_backgroundLabel->setScaledContents(true);

    // ==================== 返回按钮（透明，不遮挡背景图） ====================
    m_backButton = new QPushButton("返回", this);
    m_backButton->setGeometry(54, 33, 40, 40);
    m_backButton->setStyleSheet(
        "QPushButton { background-color: transparent; border: none; color: transparent; }"
        "QPushButton:hover { background-color: rgba(255, 255, 255, 40); border-radius: 20px; }"
        "QPushButton:pressed { background-color: rgba(255, 255, 255, 80); border-radius: 20px; }"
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
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
        );

    m_contentWidget = new QWidget();
    m_contentWidget->setStyleSheet("background: transparent;");
    m_contentWidget->setMinimumHeight(608);
    m_scrollArea->setWidget(m_contentWidget);

    // ==================== 输入框 ====================
    m_messageInput = new QLineEdit(this);
    m_messageInput->setGeometry(88, 738, 275, 36);
    m_messageInput->setPlaceholderText("输入消息...");
    m_messageInput->setStyleSheet(
        "QLineEdit { background-color: rgba(255, 255, 255, 210); border: 1px solid rgba(100, 100, 100, 150); border-radius: 5px; padding-left: 8px; color: black; }"
        );

    // ==================== 发送按钮 ====================
    m_sendButton = new QPushButton("发送", this);
    m_sendButton->setGeometry(399, 737, 35, 40);
    m_sendButton->setStyleSheet(
        "QPushButton { background-color: rgba(255, 0, 0, 80); border: 1px solid rgba(255, 255, 255, 120); color: white; }"
        "QPushButton:hover { background-color: rgba(255, 0, 0, 130); }"
        );
    m_sendButton->setAutoDefault(false);
    m_sendButton->setDefault(false);

    // ==================== 信号槽连接 ====================
    connect(m_backButton, &QPushButton::clicked, this, &ChatDialog::requestBack);

    connect(m_sendButton, &QPushButton::clicked, this, [this]() {
        QString text = m_messageInput->text().trimmed();
        if (text.isEmpty()) return;
        emit sendMessage(text);
        m_messageInput->clear();
    });

    connect(m_messageInput, &QLineEdit::returnPressed, m_sendButton, &QPushButton::click);
}

// ==================== 设置当前聊天角色 ====================
void ChatDialog::setCharacter(const QString &charId)
{
    m_currentCharId = charId;

    const QList<QLabel *> oldMessages = m_contentWidget->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
    for (QLabel *label : oldMessages) { delete label; }

    m_currentY = 10;

    QString characterName = charId;
    QString greeting = "你好，很高兴见到你。";

    if (charId == "harry") { characterName = "哈利"; greeting = "你好！最近怎么样？"; }
    else if (charId == "hermione") { characterName = "赫敏"; greeting = "你好！有什么事情想和我讨论吗？"; }
    else if (charId == "ron") { characterName = "罗恩"; greeting = "嘿！最近有什么新鲜事吗？"; }
    else if (charId == "draco") { characterName = "马尔福"; greeting = "有什么事？"; }

    QFile file(":/assets/data/characters.json");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QJsonParseError parseError;
        QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
        file.close();

        if (parseError.error == QJsonParseError::NoError && document.isObject()) {
            QJsonArray characters = document.object().value("characters").toArray();
            for (const QJsonValue &value : characters) {
                if (!value.isObject()) continue;
                QJsonObject character = value.toObject();
                if (character.value("id").toString() != charId) continue;

                QString jsonName = character.value("name").toString();
                if (!jsonName.isEmpty()) { characterName = jsonName; }

                QJsonArray openers = character.value("openers").toArray();
                if (!openers.isEmpty()) {
                    int randomIndex = QRandomGenerator::global()->bounded(openers.size());
                    QString randomGreeting = openers.at(randomIndex).toString();
                    if (!randomGreeting.isEmpty()) { greeting = randomGreeting; }
                }
                break;
            }
        }
    }

    QString backgroundPath = QString(":/assets/images/chat/bg_chat_%1.png").arg(charId);
    QPixmap characterBackground(backgroundPath);

    if (!characterBackground.isNull()) {
        m_backgroundLabel->setPixmap(characterBackground.scaled(480, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    } else {
        qDebug() << "角色背景图片加载失败，使用默认背景：" << backgroundPath;
    }

    // ==================== 5. 动态适配控件位置 ====================
    // 默认坐标（与你提供的最新代码完全一致）
    int backX = 54, backY = 33, backW = 40, backH = 40;
    int scrollX = 24, scrollY = 96, scrollW = 432, scrollH = 608;
    int inputX = 88, inputY = 738, inputW = 275, inputH = 36;
    int sendX = 399, sendY = 737, sendW = 35, sendH = 40;

    // 根据角色ID微调（你只需要在这里填入数字即可，不需要的就放空）
    if (charId == "harry") {
    } else if (charId == "hermione") {
        backX = 62;
        backY = 24;
        inputY = 735;
        sendX = 400;
        sendY = 733;
    } else if (charId == "ron") {
        backX = 62;
        inputY = 726;
        sendX = 406;
        sendY = 724;
    } else if (charId == "draco") {
        backY = 40;
        inputY = 726;
        sendY = 724;
    }

    // 应用坐标
    m_backButton->setGeometry(backX, backY, backW, backH);
    m_scrollArea->setGeometry(scrollX, scrollY, scrollW, scrollH);
    m_messageInput->setGeometry(inputX, inputY, inputW, inputH);
    m_sendButton->setGeometry(sendX, sendY, sendW, sendH);
    // =====================================================================

    // 重置聊天区域高度，自适应变化
    m_contentWidget->setMinimumHeight(m_scrollArea->height());

    m_characterName = characterName;
    appendMessage(m_characterName, greeting);
}

// ==================== 按已有历史重绘消息 ====================
void ChatDialog::setHistory(const QJsonArray &history)
{
    // 收集 user / assistant 消息，system 人设不显示在气泡里
    QList<QPair<QString, QString>> messages;

    for (const QJsonValue &value : history) {
        if (!value.isObject()) continue;

        const QJsonObject message = value.toObject();
        const QString role = message.value("role").toString();
        const QString content = message.value("content").toString().trimmed();

        if (content.isEmpty()) continue;

        if (role == "user") {
            messages.append(qMakePair(QString("我"), content));
        } else if (role == "assistant") {
            messages.append(qMakePair(m_characterName, content));
        }
    }

    // 没有历史时保持 setCharacter 里画的开场白
    if (messages.isEmpty()) return;

    const QList<QLabel *> oldMessages =
        m_contentWidget->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
    for (QLabel *label : oldMessages) { delete label; }

    m_currentY = 10;

    for (const auto &message : messages) {
        appendMessage(message.first, message.second);
    }
}

QString ChatDialog::getCurrentCharId() const
{
    return m_currentCharId;
}

// ==================== 设置聊天加载状态 ====================
void ChatDialog::setLoading(bool isLoading)
{
    if (isLoading) {
        m_messageInput->setEnabled(false);
        m_sendButton->setEnabled(false);
        m_sendButton->setText("...");
    }
    else {
        m_messageInput->setEnabled(true);
        m_sendButton->setEnabled(true);
        m_sendButton->setText("发送");
    }
}

// ==================== 追加聊天消息 ====================
void ChatDialog::appendMessage(const QString &sender, const QString &text)
{
    if (!m_contentWidget || !m_scrollArea) return;

    QLabel *messageLabel = new QLabel(m_contentWidget);
    const QString messageText = sender + "：\n" + text;
    messageLabel->setText(messageText);
    messageLabel->setWordWrap(true);
    messageLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // 【P2-1】按滚动区实际宽度计算，预留滚动条宽度，避免右侧气泡被裁切
    const int usableWidth = qMax(200, m_scrollArea->width() - 20);
    const int bubbleWidth = qMin(360, usableWidth - 16);
    messageLabel->setFixedWidth(bubbleWidth);
    messageLabel->setMargin(8);
    messageLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    QFontMetrics fontMetrics(messageLabel->font());
    const int textWidth = bubbleWidth - 28;
    QRect textRect = fontMetrics.boundingRect(QRect(0, 0, textWidth, 10000), Qt::TextWordWrap, messageText);
    int bubbleHeight = messageLabel->heightForWidth(bubbleWidth);
    if (bubbleHeight <= 0) bubbleHeight = textRect.height() + 28;
    bubbleHeight = qMax(60, bubbleHeight);
    messageLabel->setFixedHeight(bubbleHeight);

    if (sender == "我") {
        messageLabel->setStyleSheet("QLabel { background-color: rgba(255, 255, 255, 220); border-radius: 8px; padding: 6px; color: black; }");
    } else {
        messageLabel->setStyleSheet("QLabel { background-color: rgba(210, 240, 210, 220); border-radius: 8px; padding: 6px; color: black; }");
    }

    int messageX = 8;
    if (sender == "我") { messageX = usableWidth - bubbleWidth - 8; }

    messageLabel->setGeometry(messageX, m_currentY, bubbleWidth, bubbleHeight);
    messageLabel->show();

    m_currentY += bubbleHeight + 12;

    // 动态使用滚动区域的高度作为最小高度
    const int contentHeight = qMax(m_scrollArea->height(), m_currentY + 10);
    m_contentWidget->setMinimumHeight(contentHeight);

    QTimer::singleShot(0, this, [this]() {
        if (!m_scrollArea) return;
        QScrollBar *scrollBar = m_scrollArea->verticalScrollBar();
        if (scrollBar) { scrollBar->setValue(scrollBar->maximum()); }
    });
}