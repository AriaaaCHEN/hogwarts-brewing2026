#include "titlepage.h"
#include <QPushButton>
#include <QLabel>
#include <QFont>
#include "../gamedata.h"

TitlePage::TitlePage(QWidget *parent) : QWidget(parent) {
    // 1. 设置背景色（米黄色羊皮纸风）
    this->setStyleSheet("background-color: #F5EBD2;"); 

    // 2. 游戏标题大Logo
    QLabel *titleLabel = new QLabel("霍格沃茨：魔药试炼", this);
    titleLabel->setGeometry(390, 150, 500, 100); 
    QFont titleFont("Microsoft YaHei", 36, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("color: #1B4D3E;"); 

    // 3. 四个按钮（按绝对坐标往下排）
    QFont btnFont("Microsoft YaHei", 18);
    
    QPushButton *startBtn = new QPushButton("开始游戏", this);
    startBtn->setGeometry(540, 350, 200, 50);
    startBtn->setFont(btnFont);

    m_continueBtn = new QPushButton("继续游戏", this);
    m_continueBtn->setGeometry(540, 420, 200, 50);
    m_continueBtn->setFont(btnFont);

    QPushButton *introBtn = new QPushButton("游戏简介", this);
    introBtn->setGeometry(540, 490, 200, 50);
    introBtn->setFont(btnFont);

    QPushButton *exitBtn = new QPushButton("退出", this);
    exitBtn->setGeometry(540, 560, 200, 50);
    exitBtn->setFont(btnFont);

    // 4. 连接信号
    connect(startBtn, &QPushButton::clicked, this, &TitlePage::startClicked);
    connect(m_continueBtn, &QPushButton::clicked, this, &TitlePage::continueClicked);
    connect(introBtn, &QPushButton::clicked, this, &TitlePage::introClicked);
    connect(exitBtn, &QPushButton::clicked, this, &TitlePage::exitClicked);

    refreshContinueState();
}

void TitlePage::refreshContinueState() {
    m_continueBtn->setEnabled(GameData::instance().hasSave());
}