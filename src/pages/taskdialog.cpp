#include "taskdialog.h"
#include "../gamedata.h"
#include <QFont>
#include <QPainter>
#include <QPixmap>

// ================= 自定义背景绘制类 =================
class TaskBackground : public QWidget {
public:
    explicit TaskBackground(QWidget *parent = nullptr) : QWidget(parent) {
        // 加载 C 提供的竖版任务背景图
        bg.load(":/assets/images/dialogs/dialog_task_bg.png");
    }
protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        if (bg.isNull()) {
            painter.fillRect(rect(), QColor("#F5EBD2"));
            return;
        }
        // 铺满整个弹窗
        painter.drawPixmap(rect(), bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }
private:
    QPixmap bg;
};

// ==================== 1. 构造函数 ====================

TaskDialog::TaskDialog(QWidget *parent)
    : QDialog(parent),
    m_titleLabel(nullptr),
    m_infoLabel(nullptr),
    m_resumeButton(nullptr)
{
    setWindowTitle("任务详情");
    
    // 👇 1. 尺寸改成竖版，贴合 C 的图片比例 (1000x1573 约等于 1:1.57)
    setFixedSize(500, 786); 

    // 去掉系统边框，让背景图圆角完美展示
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    // 2. 铺满背景图
    TaskBackground *bgWidget = new TaskBackground(this);
    bgWidget->setGeometry(0, 0, width(), height());
    bgWidget->lower();

    // 3. 顶部标题 (图片里有了，隐藏掉)
    m_titleLabel = new QLabel("当前任务", this);
    m_titleLabel->hide(); 

    // 4. 任务内容
    m_infoLabel = new QLabel(this);
    
    // 👇 1. 修改坐标和大小：把它往中间挪，并且范围拉宽拉高
    // 弹窗宽 500，你要居中就在 x 上留出两边相等的空白
    m_infoLabel->setGeometry(120, 150, 400, 480); 
    
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_infoLabel->setTextFormat(Qt::PlainText);
    
    // 👇 2. 修改样式：加大字号、加粗、调整颜色
    m_infoLabel->setStyleSheet(
        "QLabel {"
        "    color: #4A2E15;"     // 颜色加深一点，更像墨水
        "    font-size: 18px;"    // 字号从 16 调到 18
        "    font-weight: bold;"  // 👈 加粗！
        "    background: transparent;"
        "    padding: 10px;"      // 稍微加点内边距
        "}"
        );

    // 5. 返回游戏按钮 (透明，盖在底部的美术字上)
    m_resumeButton = new QPushButton(this);
    m_resumeButton->setGeometry(150, 640, 200, 50); 
    m_resumeButton->setStyleSheet(
        "QPushButton { background-color: transparent; border: none; }"
        "QPushButton:hover { background-color: rgba(255, 255, 255, 40); border-radius: 8px; }"
        );

    m_resumeButton->setAutoDefault(false);
    m_resumeButton->setDefault(false);

    connect(m_resumeButton, &QPushButton::clicked,
            this, &TaskDialog::resumeClicked);
}

// ==================== 2. 材料名称映射 ====================

QString TaskDialog::materialDisplayName(const QString &materialId) const
{
    if (materialId == "firefly_powder") return "萤火虫粉";
    if (materialId == "snake_fang") return "蛇牙";
    if (materialId == "porcupine_quill") return "豪猪刺";
    if (materialId == "nettle") return "荨麻";
    if (materialId == "worm") return "蠕虫";
    if (materialId == "daffodil_root") return "水仙根粉";
    if (materialId == "wormwood") return "艾草";
    return materialId;
}

// ==================== 3. 更新任务详情 ====================

void TaskDialog::updateTaskInfo(int taskId)
{
    const TaskDef task = GameData::instance().taskById(taskId);

    if (task.name.isEmpty()) {
        m_infoLabel->setText("暂无任务信息。");
        return;
    }

    QString info;
    info += "任务名称：" + task.name + "\n\n";
    info += "需要制作：\n\n";

    for (const auto &target : task.targets) {
        const Recipe recipe = GameData::instance().recipeById(target.first);
        QString potionName = recipe.name.isEmpty() ? target.first : recipe.name;

        info += "- " + potionName + " × " + QString::number(target.second) + " 瓶\n";
        info += "  [材料]\n";

        if (recipe.ingredients.isEmpty()) {
            info += "    无\n";
        } else {
            for (const IngredientRule &rule : recipe.ingredients) {
                const QString materialName = materialDisplayName(rule.id);
                QString doseText = (rule.minDose == rule.maxDose) 
                    ? QString::number(rule.minDose) 
                    : QString("%1~%2").arg(rule.minDose).arg(rule.maxDose);
                
                info += QString("    槽位 %1: %2 (剂量 %3)\n")
                            .arg(rule.slotIndex + 1).arg(materialName).arg(doseText);
            }
        }

        info += "  [搅拌]\n";
        if (recipe.stirSteps.isEmpty()) {
            info += "    无\n";
        } else {
            for (const StirStep &step : recipe.stirSteps) {
                info += QString("    槽位 %1: 搅拌 %2 次\n")
                            .arg(step.afterSlot + 1).arg(step.times);
            }
        }
        info += "\n";
    }
    m_infoLabel->setText(info);
}