#include "chatlistpage.h"
#include "../gamedata.h"

#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QDebug>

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
            .scaled(480, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        );
    m_backgroundLabel->setScaledContents(true);

    // ==================== 空列表提示 ====================
    m_emptyLabel = new QLabel("暂无解锁的聊天对象", this);
    m_emptyLabel->setGeometry(56, 350, 368, 50);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(
        "color: white; font-size: 20px; font-weight: bold; background: transparent;"
        );
    m_emptyLabel->hide();
}

void ChatListPage::clearDynamicButtons()
{
    for (QPushButton *btn : m_dynamicButtons) {
        delete btn;
    }
    m_dynamicButtons.clear();
}

void ChatListPage::refreshList()
{
    clearDynamicButtons();

    // 从 GameData 读取已解锁的角色列表
    QStringList unlocked = GameData::instance().save().unlockedChars;

    if (unlocked.isEmpty()) {
        m_emptyLabel->show();
        return;
    }

    m_emptyLabel->hide();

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

    int startY = 144;
    int height = 96;
    int spacing = 24;

    for (int i = 0; i < unlocked.size(); ++i) {
        QString charId = unlocked.at(i);
        QString displayName = charId;

        // 角色 ID 到名字的映射
        if (charId == "hagrid") displayName = "海格";
        else if (charId == "hermione") displayName = "赫敏";
        else if (charId == "house_friend") displayName = "学院伙伴";
        else if (charId == "harry") displayName = "哈利";
        else if (charId == "ron") displayName = "罗恩";
        else if (charId == "draco") displayName = "德拉科";

        QPushButton *btn = new QPushButton(displayName, this);
        btn->setGeometry(56, startY + i * (height + spacing), 368, height);
        btn->setStyleSheet(buttonStyle);
        btn->setAutoDefault(false);
        btn->setDefault(false);

        connect(btn, &QPushButton::clicked, this, [this, charId]() {
            emit characterSelected(charId);
        });

        btn->show();
        m_dynamicButtons.append(btn);
    }
}