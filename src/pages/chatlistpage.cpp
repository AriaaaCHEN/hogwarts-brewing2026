#include "chatlistpage.h"
#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QDebug>

ChatListPage::ChatListPage(QWidget *parent)
    : QDialog(parent)
{
    // 恢复系统自带的标题栏和关闭按钮
    setWindowTitle("聊天列表");
    setFixedSize(480, 800);

    // ==================== 背景图片 ====================
    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);

    QPixmap bgPix(":/assets/images/chat/bg_chat_list_phone.png");
    if (!bgPix.isNull()) {
        m_backgroundLabel->setPixmap(bgPix.scaled(480, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    } else {
        m_backgroundLabel->setStyleSheet("background-color: #2C2C2C;");
    }
    m_backgroundLabel->setScaledContents(true);

    // ==================== 空列表提示 ====================
    m_emptyLabel = new QLabel("暂无聊天对象", this);
    m_emptyLabel->setGeometry(56, 350, 368, 50);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(
        "color: rgba(200, 200, 200, 180); font-size: 16px; font-weight: normal; background: transparent;"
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
    m_emptyLabel->hide();

    struct CharInfo { QString id; QString name; };
    QList<CharInfo> charList = {
        {"harry", "哈利"}, {"hermione", "赫敏"}, {"ron", "罗恩"}, {"draco", "马尔福"}
    };

    // 【人工7】去掉红色底框，改为透明热区 + 悬停高亮
    // 底图里已经画好了头像和名字，这里不再叠文字，只保留可点击的透明区域
    QString buttonStyle =
        "QPushButton {"
        "background-color: transparent; border: none; color: transparent;"
        "}"
        "QPushButton:hover { background-color: rgba(255, 255, 255, 30); border-radius: 10px; }"
        "QPushButton:pressed { background-color: rgba(255, 255, 255, 60); border-radius: 10px; }";

    const int startY = 175;
    const int buttonHeight = 117;
    const int spacing = 8;

    for (int i = 0; i < charList.size(); ++i) {
        const CharInfo &info = charList.at(i);
        QPushButton *btn = new QPushButton(this);
        btn->setGeometry(56, startY + i * (buttonHeight + spacing), 368, buttonHeight);
        btn->setStyleSheet(buttonStyle);
        btn->setAutoDefault(false);
        btn->setDefault(false);
        btn->setToolTip(info.name);

        connect(btn, &QPushButton::clicked, this, [this, id = info.id]() {
            emit characterSelected(id);
        });

        btn->show();
        m_dynamicButtons.append(btn);
    }
}