#include "taskdialog.h"

#include <QFont>

// ==================== 1. 构造函数 ====================

TaskDialog::TaskDialog(QWidget *parent)
    : QDialog(parent),
    m_titleLabel(nullptr),
    m_infoLabel(nullptr),
    m_resumeButton(nullptr)
{
    // 窗口基本设置
    setWindowTitle("任务详情");
    setFixedSize(400, 600);

    // 统一背景颜色
    setStyleSheet(
        "QDialog {"
        "    background-color: #F5EBD2;"
        "}"
        );

    // 顶部标题
    m_titleLabel = new QLabel("当前任务", this);
    m_titleLabel->setGeometry(50, 25, 300, 55);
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
    m_infoLabel->setGeometry(45, 95, 310, 400);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_infoLabel->setTextFormat(Qt::PlainText);
    m_infoLabel->setStyleSheet(
        "QLabel {"
        "    color: #1B4D3E;"
        "    font-size: 15px;"
        "    padding: 10px;"
        "}"
        );

    // 返回游戏按钮
    m_resumeButton = new QPushButton("返回游戏", this);
    m_resumeButton->setGeometry(100, 520, 200, 45);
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


// ==================== 2. 材料名称映射 ====================

QString TaskDialog::materialDisplayName(
    const QString &materialId) const
{
    if (materialId == "firefly_powder")
        return "萤火虫粉";

    if (materialId == "snake_fang")
        return "蛇牙";

    if (materialId == "porcupine_quill")
        return "豪猪刺";

    if (materialId == "nettle")
        return "荨麻";

    if (materialId == "worm")
        return "蠕虫";

    if (materialId == "daffodil_root")
        return "水仙根粉";

    if (materialId == "wormwood")
        return "艾草";

    // 未找到对应名称时，直接返回原 ID
    return materialId;
}


// ==================== 3. 更新任务详情 ====================

void TaskDialog::updateTaskInfo(int taskId)
{
    // 获取任务信息
    const TaskDef task =
        GameData::instance().taskById(taskId);

    // 判断任务是否为空
    if (task.name.isEmpty()) {
        m_infoLabel->setText("暂无任务信息。");
        return;
    }

    // 拼接任务详情
    QString info;

    info += "任务名称：" + task.name + "\n\n";
    info += "需要制作：\n\n";

    // 遍历任务目标
    for (const auto &target : task.targets) {

        // 获取配方信息
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        // 获取药水名称
        QString potionName;

        if (!recipe.name.isEmpty()) {
            potionName = recipe.name;
        } else {
            // 找不到配方名称时使用配方 ID
            potionName = target.first;
        }

        // 药水名称和制作数量
        info += "- " + potionName
                + " × " + QString::number(target.second)
                + " 瓶\n";

        // ==================== 材料要求 ====================

        info += "  [材料]\n";

        if (recipe.ingredients.isEmpty()) {

            info += "    无\n";

        } else {

            for (const IngredientRule &rule : recipe.ingredients) {

                // 材料 ID 转换为中文名称
                const QString materialName =
                    materialDisplayName(rule.id);

                // 处理剂量显示
                QString doseText;

                if (rule.minDose == rule.maxDose) {
                    doseText = QString::number(rule.minDose);
                } else {
                    doseText =
                        QString("%1~%2")
                            .arg(rule.minDose)
                            .arg(rule.maxDose);
                }

                info += QString("    槽位 %1: %2 (剂量 %3)\n")
                            .arg(rule.slotIndex + 1)
                            .arg(materialName)
                            .arg(doseText);
            }
        }

        // ==================== 搅拌要求 ====================

        info += "  [搅拌]\n";

        if (recipe.stirSteps.isEmpty()) {

            info += "    无\n";

        } else {

            for (const StirStep &step : recipe.stirSteps) {

                info += QString("    槽位 %1: 搅拌 %2 次\n")
                            .arg(step.afterSlot + 1)
                            .arg(step.times);
            }
        }

        // 不同药水之间空一行
        info += "\n";
    }

    // 显示任务详情
    m_infoLabel->setText(info);
}