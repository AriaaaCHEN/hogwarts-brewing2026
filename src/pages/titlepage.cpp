#include "titlepage.h"
#include <QPushButton>
#include <QLabel>
#include <QFont>
#include <QPixmap>
#include <QPainter>
#include <QPalette>
#include "../gamedata.h"

TitlePage::TitlePage(QWidget *parent) : QWidget(parent) {
    // 1. 设置背景图 (Cover 裁切模式)
    // 注意：假设你的 .qrc 里有这张图
    QPixmap bgPixmap(":/assets/images/reference/ref_title_v1.png");
    if (!bgPixmap.isNull()) {
        // 按比例缩放并裁切以铺满 1280x720
        bgPixmap = bgPixmap.scaled(1280, 720, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QPalette pal = this->palette();
        pal.setBrush(QPalette::Window, QBrush(bgPixmap));
        this->setPalette(pal);
        this->setAutoFillBackground(true);
    } else {
        // 如果没图，给个米黄色背景兜底
        this->setStyleSheet("background-color: #F5EBD2;");
    }

    // 2. 游戏标题大 Logo (先用文字占位，等 C 交了正式 Logo 换成 QLabel + QPixmap)
    QLabel *titleLabel = new QLabel("霍格沃茨：魔药试炼", this);
    // 根据 1280x720 居中排布
    titleLabel->setGeometry(340, 120, 600, 100); 
    QFont titleFont("Microsoft YaHei", 42, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    // 加上文字阴影防止背景太亮看不清
    titleLabel->setStyleSheet("color: #1B4D3E; background-color: rgba(255, 255, 255, 150); border-radius: 10px;");

    // 3. 四个按钮的排版
    QFont btnFont("Microsoft YaHei", 20, QFont::Bold);
    QString btnStyle = 
        "QPushButton {"
        "  background-color: rgba(27, 77, 62, 200);" // 深绿色半透明
        "  color: white;"
        "  border-radius: 10px;"
        "  border: 2px solid #F5EBD2;"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(42, 98, 61, 230);"
        "}"
        "QPushButton:disabled {"
        "  background-color: rgba(150, 150, 150, 150);" // 灰色
        "  color: #ccc;"
        "}";

    QPushButton *startBtn = new QPushButton("开始游戏", this);
    startBtn->setGeometry(490, 300, 300, 60);
    startBtn->setFont(btnFont);
    startBtn->setStyleSheet(btnStyle);

    m_continueBtn = new QPushButton("继续游戏", this);
    m_continueBtn->setGeometry(490, 380, 300, 60);
    m_continueBtn->setFont(btnFont);
    m_continueBtn->setStyleSheet(btnStyle);

    QPushButton *introBtn = new QPushButton("游戏简介", this);
    introBtn->setGeometry(490, 460, 300, 60);
    introBtn->setFont(btnFont);
    introBtn->setStyleSheet(btnStyle);

    QPushButton *exitBtn = new QPushButton("退出游戏", this);
    exitBtn->setGeometry(490, 540, 300, 60);
    exitBtn->setFont(btnFont);
    exitBtn->setStyleSheet(btnStyle);

    // 4. 版本号 (右下角)
    QLabel *versionLabel = new QLabel("v2.4.0 - Sprint 2-4", this);
    versionLabel->setGeometry(1060, 680, 200, 30);
    versionLabel->setStyleSheet("color: #333; font-size: 14px; background-color: rgba(255,255,255, 100);");

    // 5. 连接信号
    connect(startBtn, &QPushButton::clicked, this, &TitlePage::startClicked);
    connect(m_continueBtn, &QPushButton::clicked, this, &TitlePage::continueClicked);
    connect(introBtn, &QPushButton::clicked, this, &TitlePage::introClicked);
    connect(exitBtn, &QPushButton::clicked, this, &TitlePage::exitClicked);

    // 6. 刷新按钮状态
    refreshContinueState();
}

void TitlePage::refreshContinueState() {
    // 如果没有存档，就把“继续游戏”按钮置灰
    if (!GameData::instance().hasSave()) {
        m_continueBtn->setEnabled(false);
    } else {
        m_continueBtn->setEnabled(true);
    }
}