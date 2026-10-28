
#include "titlepage.h"

#include <QPushButton>
#include <QLabel>
#include <QFont>
#include <QResizeEvent>
#include <QtGlobal>

#include "../gamedata.h"

TitlePage::TitlePage(QWidget *parent)
    : QWidget(parent)
{
    // 1. 设置羊皮纸背景
    setStyleSheet("background-color: #F5EBD2;");

    // 2. 游戏标题
    titleLabel = new QLabel("霍格沃茨：魔药试炼", this);

    QFont titleFont("Microsoft YaHei", 36, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("color: #1B4D3E;");

    // 3. 创建四个按钮
    QFont btnFont("Microsoft YaHei", 18);

    startBtn = new QPushButton("开始游戏", this);
    startBtn->setFont(btnFont);

    m_continueBtn = new QPushButton("继续游戏", this);
    m_continueBtn->setFont(btnFont);

    introBtn = new QPushButton("游戏简介", this);
    introBtn->setFont(btnFont);

    exitBtn = new QPushButton("退出", this);
    exitBtn->setFont(btnFont);

    // 4. 保留原来的信号槽
    connect(
        startBtn,
        &QPushButton::clicked,
        this,
        &TitlePage::startClicked
        );

    connect(
        m_continueBtn,
        &QPushButton::clicked,
        this,
        &TitlePage::continueClicked
        );

    connect(
        introBtn,
        &QPushButton::clicked,
        this,
        &TitlePage::introClicked
        );

    connect(
        exitBtn,
        &QPushButton::clicked,
        this,
        &TitlePage::exitClicked
        );

    // 5. 初始化继续游戏按钮状态
    refreshContinueState();

    // 6. 初始化控件位置
    updateLayout();
}

// ================= 动态布局 =================

void TitlePage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    updateLayout();
}

void TitlePage::updateLayout()
{
    const int w = width();
    const int h = height();

    if (w <= 0 || h <= 0) {
        return;
    }

    // 控件尺寸
    const int titleW = 500;
    const int titleH = 100;

    const int buttonW = 200;
    const int buttonH = 50;

    // 布局间距
    const int titleToButtonGap = 80;
    const int buttonGap = 20;

    // 整体内容高度：
    // 标题 100 + 间距 80 + 按钮 4*50 + 按钮间距 3*20 = 440
    const int totalHeight =
        titleH
        + titleToButtonGap
        + 4 * buttonH
        + 3 * buttonGap;

    // 整体垂直居中
    int startY = (h - totalHeight) / 2;

    // 防止屏幕高度较小时，起始位置为负数
    startY = qMax(0, startY);

    // 所有控件水平居中
    const int titleX = (w - titleW) / 2;
    const int buttonX = (w - buttonW) / 2;

    // 标题
    const int titleY = startY;

    titleLabel->setGeometry(
        titleX,
        titleY,
        titleW,
        titleH
        );

    // 开始游戏按钮
    const int startYButton =
        titleY + titleH + titleToButtonGap;

    startBtn->setGeometry(
        buttonX,
        startYButton,
        buttonW,
        buttonH
        );

    // 继续游戏按钮
    const int continueY =
        startYButton + buttonH + buttonGap;

    m_continueBtn->setGeometry(
        buttonX,
        continueY,
        buttonW,
        buttonH
        );

    // 游戏简介按钮
    const int introY =
        continueY + buttonH + buttonGap;

    introBtn->setGeometry(
        buttonX,
        introY,
        buttonW,
        buttonH
        );

    // 退出按钮
    const int exitY =
        introY + buttonH + buttonGap;

    exitBtn->setGeometry(
        buttonX,
        exitY,
        buttonW,
        buttonH
        );
}

// ================= 刷新继续游戏状态 =================

void TitlePage::refreshContinueState()
{
    if (m_continueBtn) {
        m_continueBtn->setEnabled(
            GameData::instance().hasSave()
            );
    }
}
