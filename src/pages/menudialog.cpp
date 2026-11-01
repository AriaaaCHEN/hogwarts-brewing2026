#include "menudialog.h"

#include <QFont>

MenuDialog::MenuDialog(QWidget *parent)
    : QDialog(parent),
    m_titleLabel(nullptr),
    m_saveButton(nullptr),
    m_settingsButton(nullptr),
    m_resumeButton(nullptr),
    m_exitButton(nullptr)
{
    // 窗口基本设置
    setWindowTitle("游戏菜单");
    setFixedSize(400, 500);

    // 统一背景颜色
    setStyleSheet(
        "QDialog {"
        "    background-color: #F5EBD2;"
        "}"
        );

    // 顶部标题
    m_titleLabel = new QLabel("菜单", this);
    m_titleLabel->setGeometry(50, 35, 300, 55);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "QLabel {"
        "    color: #1B4D3E;"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "}"
        );

    // 按钮统一样式
    QString buttonStyle =
        "QPushButton {"
        "    background-color: #1B4D3E;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 18px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #286B56;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #12372C;"
        "}";

    // 保存游戏
    m_saveButton = new QPushButton("保存游戏", this);
    m_saveButton->setGeometry(100, 125, 200, 45);
    m_saveButton->setStyleSheet(buttonStyle);
    m_saveButton->setAutoDefault(false);
    m_saveButton->setDefault(false);

    // 设置
    m_settingsButton = new QPushButton("设置", this);
    m_settingsButton->setGeometry(100, 205, 200, 45);
    m_settingsButton->setStyleSheet(buttonStyle);
    m_settingsButton->setAutoDefault(false);
    m_settingsButton->setDefault(false);

    // 返回游戏
    m_resumeButton = new QPushButton("返回游戏", this);
    m_resumeButton->setGeometry(100, 285, 200, 45);
    m_resumeButton->setStyleSheet(buttonStyle);
    m_resumeButton->setAutoDefault(false);
    m_resumeButton->setDefault(false);

    // 退出游戏
    m_exitButton = new QPushButton("退出游戏", this);
    m_exitButton->setGeometry(100, 365, 200, 45);
    m_exitButton->setStyleSheet(buttonStyle);
    m_exitButton->setAutoDefault(false);
    m_exitButton->setDefault(false);

    // 信号连接
    connect(m_saveButton, &QPushButton::clicked,
            this, &MenuDialog::saveClicked);

    connect(m_settingsButton, &QPushButton::clicked,
            this, &MenuDialog::settingsClicked);

    connect(m_resumeButton, &QPushButton::clicked,
            this, &MenuDialog::resumeClicked);

    connect(m_exitButton, &QPushButton::clicked,
            this, &MenuDialog::exitClicked);
}