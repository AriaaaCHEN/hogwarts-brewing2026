#include "chatlistpage.h"

#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QDebug>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>

ChatListPage::ChatListPage(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("聊天列表");
    setFixedSize(480, 800);

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);

    m_backgroundLabel->setPixmap(
        QPixmap(":/images/assets/images/reference/ref_chat_list_v1.png")
            .scaled(
                480,
                800,
                Qt::IgnoreAspectRatio,
                Qt::SmoothTransformation
                )
        );

    m_backgroundLabel->setScaledContents(true);

    // ==================== 空列表提示 ====================

    m_emptyLabel = new QLabel("暂无聊天对象", this);
    m_emptyLabel->setGeometry(56, 350, 368, 50);
    m_emptyLabel->setAlignment(Qt::AlignCenter);

    m_emptyLabel->setStyleSheet(
        "color: white;"
        "font-size: 20px;"
        "font-weight: bold;"
        "background: transparent;"
        );

    m_emptyLabel->hide();
}


// ==================== 清除动态按钮 ====================

void ChatListPage::clearDynamicButtons()
{
    for (QPushButton *btn : m_dynamicButtons) {
        delete btn;
    }

    m_dynamicButtons.clear();
}


// ==================== 刷新聊天列表 ====================

void ChatListPage::refreshList()
{
    clearDynamicButtons();

    m_emptyLabel->hide();

    // ==================== 从 JSON 读取全部角色 ====================

    QFile file(":/assets/data/characters.json");

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {

        qDebug() << "无法打开 characters.json";

        m_emptyLabel->setText("角色数据加载失败");
        m_emptyLabel->show();

        return;
    }

    QJsonParseError parseError;

    QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    file.close();

    if (parseError.error != QJsonParseError::NoError
        || !document.isObject()) {

        qDebug() << "characters.json 解析失败："
                 << parseError.errorString();

        m_emptyLabel->setText("角色数据加载失败");
        m_emptyLabel->show();

        return;
    }

    QJsonArray characters =
        document.object().value("characters").toArray();

    if (characters.isEmpty()) {

        m_emptyLabel->setText("暂无聊天对象");
        m_emptyLabel->show();

        return;
    }

    // ==================== 按钮样式 ====================

    QString buttonStyle =
        "QPushButton {"
        "background-color: rgba(255, 0, 0, 80);"
        "border: 1px solid rgba(255, 255, 255, 120);"
        "color: white;"
        "font-size: 18px;"
        "}"
        "QPushButton:hover {"
        "background-color: rgba(255, 0, 0, 130);"
        "}";

    // ==================== 生成角色按钮 ====================

    const int startY = 144;
    const int buttonHeight = 96;
    const int spacing = 24;

    int buttonIndex = 0;

    for (const QJsonValue &value : characters) {

        if (!value.isObject()) {
            continue;
        }

        QJsonObject character = value.toObject();

        QString charId =
            character.value("id").toString();

        QString displayName =
            character.value("name").toString();

        // 缺少必要字段时跳过该角色
        if (charId.isEmpty() || displayName.isEmpty()) {
            qDebug() << "跳过无效角色数据：" << character;
            continue;
        }

        QPushButton *btn =
            new QPushButton(displayName, this);

        btn->setGeometry(
            56,
            startY + buttonIndex * (buttonHeight + spacing),
            368,
            buttonHeight
            );

        btn->setStyleSheet(buttonStyle);
        btn->setAutoDefault(false);
        btn->setDefault(false);

        connect(btn, &QPushButton::clicked, this, [this, charId]() {
            emit characterSelected(charId);
        });

        btn->show();

        m_dynamicButtons.append(btn);

        ++buttonIndex;
    }

    // 如果 JSON 有内容，但没有有效角色
    if (buttonIndex == 0) {

        m_emptyLabel->setText("暂无可用聊天对象");
        m_emptyLabel->show();
    }
}