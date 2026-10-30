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
    // ==================== 窗口设置 ====================

    setFixedSize(600, 800);

    // 设置无边框弹窗
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);

    // ==================== 背景图片 ====================

    m_backgroundLabel = new QLabel(this);
    m_backgroundLabel->setGeometry(0, 0, 600, 800);

    QPixmap backgroundPixmap(
        ":/images/assets/images/reference/ref_chat_list_v1.png"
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

    // ==================== 哈利按钮 ====================

    m_harryButton = new QPushButton(this);
    m_harryButton->setGeometry(70, 170, 460, 110);
    m_harryButton->setStyleSheet(debugButtonStyle);
    m_harryButton->setAutoDefault(false);
    m_harryButton->setDefault(false);

    // ==================== 赫敏按钮 ====================

    m_hermioneButton = new QPushButton(this);
    m_hermioneButton->setGeometry(70, 300, 460, 110);
    m_hermioneButton->setStyleSheet(debugButtonStyle);
    m_hermioneButton->setAutoDefault(false);
    m_hermioneButton->setDefault(false);

    // ==================== 罗恩按钮 ====================

    m_ronButton = new QPushButton(this);
    m_ronButton->setGeometry(70, 430, 460, 110);
    m_ronButton->setStyleSheet(debugButtonStyle);
    m_ronButton->setAutoDefault(false);
    m_ronButton->setDefault(false);

    // ==================== 德拉科按钮 ====================

    m_dracoButton = new QPushButton(this);
    m_dracoButton->setGeometry(70, 560, 460, 110);
    m_dracoButton->setStyleSheet(debugButtonStyle);
    m_dracoButton->setAutoDefault(false);
    m_dracoButton->setDefault(false);

    // ==================== 返回按钮 ====================

    m_backButton = new QPushButton(this);
    m_backButton->setGeometry(100, 710, 100, 70);
    m_backButton->setStyleSheet(debugButtonStyle);
    m_backButton->setAutoDefault(false);
    m_backButton->setDefault(false);

    // ==================== 右上角关闭按钮 ====================

    QPushButton *closeBtn = new QPushButton("X", this);
    closeBtn->setGeometry(540, 20, 40, 40);
    closeBtn->setStyleSheet(
        "QPushButton {"
        "    background: rgba(0,0,0,150);"
        "    color: white;"
        "    border-radius: 20px;"
        "    font-size: 20px;"
        "}"
        );
    closeBtn->setAutoDefault(false);
    closeBtn->setDefault(false);

    // ==================== 信号连接 ====================

    connect(m_harryButton, &QPushButton::clicked,
            this, [this]() {
                emit characterSelected("harry");
            });

    connect(m_hermioneButton, &QPushButton::clicked,
            this, [this]() {
                emit characterSelected("hermione");
            });

    connect(m_ronButton, &QPushButton::clicked,
            this, [this]() {
                emit characterSelected("ron");
            });

    connect(m_dracoButton, &QPushButton::clicked,
            this, [this]() {
                emit characterSelected("draco");
            });

    connect(m_backButton, &QPushButton::clicked,
            this, &ChatListPage::requestBack);

    connect(closeBtn, &QPushButton::clicked,
            this, &ChatListPage::requestBack);
}