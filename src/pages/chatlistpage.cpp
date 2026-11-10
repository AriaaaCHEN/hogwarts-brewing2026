#include "chatlistpage.h"

#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QDebug>

ChatListPage::ChatListPage(QWidget *parent)
    : QDialog(parent)
{
    // 1. 去掉系统标题栏，设为透明背景
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(480, 800);

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);

    // 修正后的正确路径
    QPixmap bgPix(":/assets/images/reference/ref_chat_list_v1.png");
    if (!bgPix.isNull()) {
        m_backgroundLabel->setPixmap(
            bgPix.scaled(480, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            );
    } else {
        m_backgroundLabel->setStyleSheet("background-color: #2C2C2C;");
        qDebug() << "警告：聊天列表背景图加载失败！";
    }
    m_backgroundLabel->setScaledContents(true);

    // ==================== 空列表提示 ====================

    m_emptyLabel = new QLabel("暂无聊天对象", this);
    m_emptyLabel->setGeometry(56, 350, 368, 50);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(
        "color: rgba(200, 200, 200, 180);"
        "font-size: 16px;"
        "font-weight: normal;"
        "background: transparent;"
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

    // ==================== 固定四位常驻角色 ====================
    struct CharInfo {
        QString id;
        QString name;
    };

    QList<CharInfo> charList = {
        {"harry", "哈利"},
        {"hermione", "赫敏"},
        {"ron", "罗恩"},
        {"draco", "马尔福"}
    };

    // ==================== 按钮样式 ====================

    QString buttonStyle =
        "QPushButton {"
        "background-color: rgba(255, 0, 0, 80);"
        "border: 1px solid rgba(255, 255, 255, 120);"
        "color: white;"
        "font-size: 18px;"
        "border-radius: 10px;"
        "}"
        "QPushButton:hover {"
        "background-color: rgba(255, 0, 0, 130);"
        "}";

    // ==================== 生成角色按钮 ====================

    const int startY = 144;
    const int buttonHeight = 96;
    const int spacing = 24;

    for (int i = 0; i < charList.size(); ++i) {
        const CharInfo &info = charList.at(i);

        QPushButton *btn = new QPushButton(info.name, this);
        btn->setGeometry(56, startY + i * (buttonHeight + spacing), 368, buttonHeight);
        btn->setStyleSheet(buttonStyle);
        btn->setAutoDefault(false);
        btn->setDefault(false);

        connect(btn, &QPushButton::clicked, this, [this, id = info.id]() {
            emit characterSelected(id);
        });

        btn->show();
        m_dynamicButtons.append(btn);
    }
}