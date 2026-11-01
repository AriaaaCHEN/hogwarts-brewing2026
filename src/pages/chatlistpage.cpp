#include "chatlistpage.h"

#include <QLabel>
#include <QPushButton>
#include <QPixmap>

// 半透明红色调试按钮样式
static const QString debugButtonStyle =
    "QPushButton {"
    "    background: rgba(255, 0, 0, 100);"
    "    border: 1px solid red;"
    "}";

ChatListPage::ChatListPage(QWidget *parent)
    : QDialog(parent),
    m_backgroundLabel(nullptr),
    m_harryButton(nullptr),
    m_hermioneButton(nullptr),
    m_ronButton(nullptr),
    m_dracoButton(nullptr),
    m_backButton(nullptr)
{
    // 拉长为 600x800
    setFixedSize(600, 800);
    setWindowTitle("聊天列表");

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 600, 800);

    QPixmap backgroundPixmap(":/images/assets/images/reference/ref_chat_list_v1.png");

    if (!backgroundPixmap.isNull()) {
        // 强制拉伸铺满，绝对不裁剪任何边缘
        m_backgroundLabel->setPixmap(
            backgroundPixmap.scaled(600, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            );
    }

    m_backgroundLabel->lower();

    // ==================== 角色列表按钮 ====================
    // 坐标基于 600x800 重新计算

    m_harryButton = new QPushButton(this);
    m_harryButton->setGeometry(70, 140, 460, 120);
    m_harryButton->setStyleSheet(debugButtonStyle);
    m_harryButton->setAutoDefault(false);
    m_harryButton->setDefault(false);

    m_hermioneButton = new QPushButton(this);
    m_hermioneButton->setGeometry(70, 280, 460, 120);
    m_hermioneButton->setStyleSheet(debugButtonStyle);
    m_hermioneButton->setAutoDefault(false);
    m_hermioneButton->setDefault(false);

    m_ronButton = new QPushButton(this);
    m_ronButton->setGeometry(70, 420, 460, 120);
    m_ronButton->setStyleSheet(debugButtonStyle);
    m_ronButton->setAutoDefault(false);
    m_ronButton->setDefault(false);

    m_dracoButton = new QPushButton(this);
    m_dracoButton->setGeometry(70, 560, 460, 120);
    m_dracoButton->setStyleSheet(debugButtonStyle);
    m_dracoButton->setAutoDefault(false);
    m_dracoButton->setDefault(false);

    // ==================== 底部返回按钮 ====================

    m_backButton = new QPushButton(this);
    m_backButton->setGeometry(70, 710, 100, 60);
    m_backButton->setStyleSheet(debugButtonStyle);
    m_backButton->setAutoDefault(false);
    m_backButton->setDefault(false);

    // ==================== 信号连接 ====================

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

    // 左上角自带的返回按钮点击时退出
    connect(m_backButton, &QPushButton::clicked, this, &ChatListPage::requestBack);
}