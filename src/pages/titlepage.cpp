#include "titlepage.h"
#include <QPushButton>
#include <QLabel>
#include <QFont>
#include <QPixmap>
#include <QPalette>
#include <QBrush>
#include "../gamedata.h"

TitlePage::TitlePage(QWidget *parent) : QWidget(parent) {
    // 1. 背景图 (Cover 裁切)
    QPixmap bg(":/assets/images/reference/ref_title_v1.png");
    if (!bg.isNull()) {
        QPixmap scaled = bg.scaled(1280, 720, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QPixmap cropped = scaled.copy((scaled.width() - 1280)/2, (scaled.height() - 720)/2, 1280, 720);
        QPalette pal = this->palette();
        pal.setBrush(QPalette::Window, QBrush(cropped));
        this->setPalette(pal);
        this->setAutoFillBackground(true);
    } else {
        this->setStyleSheet("background-color: #F5EBD2;");
    }

    // 2. 游戏标题
    //已删除，改用图片

    // 3. 按钮样式（背景透明，只显示悬停时的微光，因为原图已经有按钮框了）
    QFont btnFont("Microsoft YaHei", 20, QFont::Bold);
    QString btnStyle = 
        "QPushButton {"
        "  background-color: transparent;"
        "  color: #F5EBD2;" // 羊皮纸白
        "  border: none;"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(255, 215, 0, 50);" // 悬停时泛金光
        "}"
        "QPushButton:pressed {"
        "  background-color: rgba(255, 215, 0, 100);"
        "}";

    // 👇 核心：严格对准原图的四个按钮框
    // 坐标：x=500, w=280 (居中偏右一点点，因为原图按钮在右边)
    
    QPushButton *startBtn = new QPushButton("", this);
    startBtn->setGeometry(500, 360, 280, 50);
    startBtn->setFont(btnFont);
    startBtn->setStyleSheet(btnStyle);

    m_continueBtn = new QPushButton("", this);
    m_continueBtn->setGeometry(500, 430, 280, 50);
    m_continueBtn->setFont(btnFont);
    m_continueBtn->setStyleSheet(btnStyle);

    QPushButton *introBtn = new QPushButton("", this);
    introBtn->setGeometry(500, 500, 280, 50);
    introBtn->setFont(btnFont);
    introBtn->setStyleSheet(btnStyle);

    QPushButton *exitBtn = new QPushButton("", this);
    exitBtn->setGeometry(500, 570, 280, 50);
    exitBtn->setFont(btnFont);
    exitBtn->setStyleSheet(btnStyle);

    // 4. 版本号
    QLabel *versionLabel = new QLabel("v2.5.0 - Sprint 2-5", this);
    versionLabel->setGeometry(1050, 680, 200, 30);
    versionLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    versionLabel->setStyleSheet("color: rgba(255, 255, 255, 180); font-size: 14px; background: transparent;");

    // 5. 信号连接
    connect(startBtn, &QPushButton::clicked, this, &TitlePage::startClicked);
    connect(m_continueBtn, &QPushButton::clicked, this, &TitlePage::continueClicked);
    connect(introBtn, &QPushButton::clicked, this, &TitlePage::introClicked);
    connect(exitBtn, &QPushButton::clicked, this, &TitlePage::exitClicked);

    refreshContinueState();
}

void TitlePage::refreshContinueState() {
    m_continueBtn->setEnabled(GameData::instance().hasSave());
}