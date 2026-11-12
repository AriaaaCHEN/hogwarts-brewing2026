#include "menudialog.h"
#include <QFont>
#include <QLabel>
#include <QPushButton>

MenuDialog::MenuDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("游戏菜单");
    setFixedSize(400, 550); // 高度稍微拉长一点，放下 5 个按钮

    setStyleSheet("QDialog { background-color: #F5EBD2; }");

    // 顶部标题
    QLabel *titleLabel = new QLabel("菜单", this);
    titleLabel->setGeometry(50, 30, 300, 55);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("color: #1B4D3E; font-size: 28px; font-weight: bold;");

    // 按钮统一样式
    QString buttonStyle =
        "QPushButton {"
        "    background-color: #1B4D3E; color: white; border: none; border-radius: 8px; font-size: 18px;"
        "}"
        "QPushButton:hover { background-color: #286B56; }"
        "QPushButton:pressed { background-color: #12372C; }";

    // 1. 继续游戏
    QPushButton *resumeBtn = new QPushButton("继续游戏", this);
    resumeBtn->setGeometry(100, 110, 200, 45);
    resumeBtn->setStyleSheet(buttonStyle);
    resumeBtn->setAutoDefault(false);
    connect(resumeBtn, &QPushButton::clicked, this, &MenuDialog::resumeClicked);

    // 2. 保存游戏
    QPushButton *saveBtn = new QPushButton("保存游戏", this);
    saveBtn->setGeometry(100, 180, 200, 45);
    saveBtn->setStyleSheet(buttonStyle);
    saveBtn->setAutoDefault(false);
    connect(saveBtn, &QPushButton::clicked, this, &MenuDialog::saveClicked);

    // 3. 新游戏
    QPushButton *newGameBtn = new QPushButton("新游戏", this);
    newGameBtn->setGeometry(100, 250, 200, 45);
    newGameBtn->setStyleSheet(buttonStyle);
    newGameBtn->setAutoDefault(false);
    connect(newGameBtn, &QPushButton::clicked, this, &MenuDialog::newGameClicked);

    // 4. 返回标题
    QPushButton *backBtn = new QPushButton("返回标题", this);
    backBtn->setGeometry(100, 320, 200, 45);
    backBtn->setStyleSheet(buttonStyle);
    backBtn->setAutoDefault(false);
    connect(backBtn, &QPushButton::clicked, this, &MenuDialog::backToTitleClicked);

    // 5. 退出游戏
    QPushButton *exitBtn = new QPushButton("退出游戏", this);
    exitBtn->setGeometry(100, 390, 200, 45);
    exitBtn->setStyleSheet("background-color: #AE0001; color: white; border: none; border-radius: 8px; font-size: 18px;");
    exitBtn->setAutoDefault(false);
    connect(exitBtn, &QPushButton::clicked, this, &MenuDialog::exitClicked);
}