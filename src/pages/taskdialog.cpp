#include "taskdialog.h"

#include <QFont>

TaskDialog::TaskDialog(QWidget *parent)
    : QDialog(parent),
    m_titleLabel(nullptr),
    m_infoLabel(nullptr),
    m_resumeButton(nullptr)
{
    // 窗口基本设置
    setWindowTitle("任务详情");
    setFixedSize(400, 500);

    // 统一背景颜色
    setStyleSheet(
        "QDialog {"
        "    background-color: #F5EBD2;"
        "}"
        );

    // 顶部标题
    m_titleLabel = new QLabel("当前任务", this);
    m_titleLabel->setGeometry(50, 30, 300, 55);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "QLabel {"
        "    color: #1B4D3E;"
        "    font-size: 26px;"
        "    font-weight: bold;"
        "}"
        );

    // 任务内容
    m_infoLabel = new QLabel(this);
    m_infoLabel->setGeometry(45, 110, 310, 280);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_infoLabel->setStyleSheet(
        "QLabel {"
        "    color: #1B4D3E;"
        "    font-size: 17px;"
        "    padding: 10px;"
        "}"
        );

    // 返回游戏按钮
    m_resumeButton = new QPushButton("返回游戏", this);
    m_resumeButton->setGeometry(100, 420, 200, 45);
    m_resumeButton->setStyleSheet(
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
        "}"
        );
    m_resumeButton->setAutoDefault(false);
    m_resumeButton->setDefault(false);

    // 信号连接
    connect(m_resumeButton, &QPushButton::clicked,
            this, &TaskDialog::resumeClicked);
}

void TaskDialog::updateTaskInfo(int taskId)
{
    // 获取任务信息（按值返回）
    TaskDef task = GameData::instance().taskById(taskId);

    // 判断是否为空（结构体不能当 bool 判断，用 name 判空）
    if (task.name.isEmpty()) {
        m_infoLabel->setText("暂无任务信息。");
        return;
    }

    // 拼接任务详情
    QString info;
    info += "任务名称：" + task.name + "\n\n";
    info += "需要制作：\n";

    for (const auto &target : task.targets) {
        // 获取配方信息（按值返回）
        Recipe recipe = GameData::instance().recipeById(target.first);

        QString potionName;

        // 判断配方是否为空
        if (!recipe.name.isEmpty()) {
            potionName = recipe.name;
        } else {
            potionName = target.first; // 如果找不到配方名，就用 ID
        }

        info += "- " + potionName
                + " × " + QString::number(target.second)
                + " 瓶\n";
    }

    m_infoLabel->setText(info);
}