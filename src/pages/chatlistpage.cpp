
#include "chatlistpage.h"

#include <QLabel>
#include <QPushButton>
#include <QPixmap>

ChatListPage::ChatListPage(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("聊天列表");
    setFixedSize(480, 800);

    // 背景图片
    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 480, 800);
    m_backgroundLabel->setPixmap(
        QPixmap(":/images/assets/images/reference/ref_chat_list_v1.png")
            .scaled(480, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        );
    m_backgroundLabel->setScaledContents(true);

    // 角色按钮统一样式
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

    // Harry
    m_harryButton = new QPushButton("哈利", this);
    m_harryButton->setGeometry(56, 144, 368, 96);
    m_harryButton->setStyleSheet(buttonStyle);
    m_harryButton->setAutoDefault(false);
    m_harryButton->setDefault(false);

    // Hermione
    m_hermioneButton = new QPushButton("赫敏", this);
    m_hermioneButton->setGeometry(56, 264, 368, 96);
    m_hermioneButton->setStyleSheet(buttonStyle);
    m_hermioneButton->setAutoDefault(false);
    m_hermioneButton->setDefault(false);

    // Ron
    m_ronButton = new QPushButton("罗恩", this);
    m_ronButton->setGeometry(56, 384, 368, 96);
    m_ronButton->setStyleSheet(buttonStyle);
    m_ronButton->setAutoDefault(false);
    m_ronButton->setDefault(false);

    // Draco
    m_dracoButton = new QPushButton("德拉科", this);
    m_dracoButton->setGeometry(56, 504, 368, 96);
    m_dracoButton->setStyleSheet(buttonStyle);
    m_dracoButton->setAutoDefault(false);
    m_dracoButton->setDefault(false);

    // 返回按钮
    m_backButton = new QPushButton("返回", this);
    m_backButton->setGeometry(56, 704, 80, 48);
    m_backButton->setStyleSheet(buttonStyle);
    m_backButton->setAutoDefault(false);
    m_backButton->setDefault(false);

    // 角色选择信号
    connect(m_harryButton, &QPushButton::clicked, this, [this]() {
        emit characterSelected("harry");
    });

    connect(m_hermioneButton, &QPushButton::clicked, this, [this]() {
        emit characterSelected("hermione");
    });

    connect(m_ronButton, &QPushButton::clicked, this, [this]() {
        emit characterSelected("ron");
    });

    connect(m_dracoButton, &QPushButton::clicked, this, [this]() {
        emit characterSelected("draco");
    });

    // 返回按钮
    connect(m_backButton, &QPushButton::clicked,
            this, &ChatListPage::requestBack);
}
