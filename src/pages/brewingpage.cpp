#include "brewingpage.h"

#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QFont>
#include <QDebug>
#include <QtGlobal>

// ==================== 构造函数：UI 初始化 ====================
BrewingPage::BrewingPage(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("魔药熬制");
    setStyleSheet(
        "QWidget { background-color: transparent; "
        "color: #5C3317; font-family: 'Microsoft YaHei'; }"
        );

    // ==================== 1. 顶部任务状态栏 ====================
    topInfoLabel = new QLabel("新手教程 / 目标: 0/1", this);
    topInfoLabel->setGeometry(390, 15, 500, 45);
    topInfoLabel->setAlignment(Qt::AlignCenter);
    topInfoLabel->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));
    topInfoLabel->setStyleSheet(
        "QLabel { background-color: transparent; "
        "color: #4A2E15; border: none; }"
        );

    // ==================== 2. 右上角导航按钮 ====================
    QString navNames[3] = {"菜单", "任务", "对话"};
    for (int i = 0; i < 3; ++i) {
        navBtns[i] = new QPushButton(navNames[i], this);
        navBtns[i]->setGeometry(1200, 20 + i * 65, 50, 50);
        navBtns[i]->setStyleSheet(
            "QPushButton { background-color: transparent; color: #4A2E15; "
            "border: 2px solid #8B4513; border-radius: 25px; font-size: 12px; font-weight: bold; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
            );
    }
    // 连接导航信号，供组长A接收
    connect(navBtns[0], &QPushButton::clicked, this, &BrewingPage::navMenuClicked);
    connect(navBtns[1], &QPushButton::clicked, this, &BrewingPage::navTaskClicked);
    connect(navBtns[2], &QPushButton::clicked, this, &BrewingPage::navDialogClicked);

    // ==================== 3. 顶部原料按钮 ====================
    materialNames = {
        "萤火虫粉", "蛇牙", "豪猪刺", "荨麻",
        "蠕虫", "水仙根粉", "艾草"
    };

    const int matCount = materialNames.size();
    const int matW = 110;
    const int matH = 80;
    const int matGap = 15;

    const int totalMatWidth = matCount * matW + (matCount - 1) * matGap;
    const int matStartX = (1280 - totalMatWidth) / 2;
    const int matY = 110;

    for (int i = 0; i < matCount; ++i) {
        QPushButton *btn = new QPushButton(materialNames[i], this);
        btn->setGeometry(matStartX + i * (matW + matGap), matY, matW, matH);
        btn->setStyleSheet(
            "QPushButton { background-color: transparent; border: 2px dashed #8B4513; "
            "border-radius: 10px; font-size: 15px; font-weight: bold; }"
            "QPushButton:hover { background-color: rgba(210, 180, 140, 80); border: 2px solid #8B4513; }"
            );
        materialBtns.append(btn);
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            onMaterialClicked(materialNames[i]);
        });
    }

    // ==================== 4. 中间四个操作槽位 ====================
    const int slotW = 150;
    const int slotH = 100;
    const int slotGap = 40;

    const int totalSlotWidth = SLOT_COUNT * slotW + (SLOT_COUNT - 1) * slotGap;
    const int slotStartX = (1280 - totalSlotWidth) / 2;
    const int slotY = 250;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        slotBtns[i] = new QPushButton(QString("槽位 %1\n未放入材料").arg(i + 1), this);
        slotBtns[i]->setGeometry(slotStartX + i * (slotW + slotGap), slotY, slotW, slotH);
        slotBtns[i]->setFont(QFont("Microsoft YaHei", 14));
        slotBtns[i]->setStyleSheet(
            "QPushButton { background-color: transparent; border: 2px dashed #8B4513; border-radius: 8px; }"
            "QPushButton:hover { background-color: rgba(210, 180, 140, 60); }"
            );
        connect(slotBtns[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onSlotClicked();
        });

        minusBtn[i] = new QPushButton("-", this);
        minusBtn[i]->setGeometry(slotStartX + i * (slotW + slotGap), slotY + slotH + 10, 40, 40);
        minusBtn[i]->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));
        minusBtn[i]->setStyleSheet(
            "QPushButton { background-color: transparent; border: 1px solid #8B4513; border-radius: 20px; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
            );
        connect(minusBtn[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onDoseMinusClicked();
        });

        doseLabel[i] = new QLabel("0", this);
        doseLabel[i]->setGeometry(slotStartX + i * (slotW + slotGap) + 45, slotY + slotH + 10, 60, 40);
        doseLabel[i]->setAlignment(Qt::AlignCenter);
        doseLabel[i]->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));
        doseLabel[i]->setStyleSheet(
            "QLabel { background-color: transparent; color: #4A2E15; border: none; }"
            );

        plusBtn[i] = new QPushButton("+", this);
        plusBtn[i]->setGeometry(slotStartX + i * (slotW + slotGap) + 110, slotY + slotH + 10, 40, 40);
        plusBtn[i]->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));
        plusBtn[i]->setStyleSheet(
            "QPushButton { background-color: transparent; border: 1px solid #8B4513; border-radius: 20px; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
            );
        connect(plusBtn[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onDosePlusClicked();
        });

        slotMaterials[i] = "";
        slotDoses[i] = 0;
        doseLabel[i]->setText("0");
    }

    // ==================== 5. 底部熬制区域 ====================
    startBrewBtn = new QPushButton("开始\n熬制", this);
    startBrewBtn->setGeometry(150, 520, 120, 120);
    startBrewBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
    startBrewBtn->setStyleSheet(
        "QPushButton { background-color: transparent; color: #8B4513; border: 4px solid #8B4513; border-radius: 60px; }"
        "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
        "QPushButton:disabled { color: #A9A9A9; border-color: #A9A9A9; }"
        );
    connect(startBrewBtn, &QPushButton::clicked, this, &BrewingPage::startBrewing);

    brewProgressBar = new QProgressBar(this);
    brewProgressBar->setGeometry(390, 650, 500, 30);
    brewProgressBar->setRange(0, 100);
    brewProgressBar->setValue(0);
    brewProgressBar->setTextVisible(true);
    brewProgressBar->setFormat("%p%");
    brewProgressBar->setStyleSheet(
        "QProgressBar { background-color: transparent; color: #4A2E15; border: 2px solid #8B4513; border-radius: 15px; text-align: center; font-weight: bold; }"
        "QProgressBar::chunk { background-color: rgba(139, 69, 19, 180); border-radius: 12px; }"
        );
    brewProgressBar->hide();

    // ==================== 6. 定时器与初始状态 ====================
    brewTimer = new QTimer(this);
    brewTimer->setInterval(1000);
    connect(brewTimer, &QTimer::timeout, this, &BrewingPage::onBrewTimerTimeout);

    // 默认启动教程
    setupTask(0);
}

// ==================== 7. 点击操作槽位 ====================
void BrewingPage::onSlotClicked()
{
    if (isBrewing) return;
    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT) return;

    updateSlotHighlight();
    if (topInfoLabel != nullptr) {
        topInfoLabel->setText(QString("已选槽位 %1 / 目标: %2/%3")
                                  .arg(selectedSlotIndex + 1).arg(currentBottleCount).arg(targetBottleCount));
    }
}

// ==================== 8. 点击顶部原料按钮 ====================
void BrewingPage::onMaterialClicked(const QString &materialName)
{
    if (isBrewing) return;
    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT) {
        if (topInfoLabel != nullptr) topInfoLabel->setText("请先点击一个操作槽位，再选择原料");
        return;
    }
    if (materialName.isEmpty()) return;

    slotMaterials[selectedSlotIndex] = materialName;
    slotDoses[selectedSlotIndex] = 1; // 初始为1

    updateSlotDisplay(selectedSlotIndex);
    updateDoseColor(selectedSlotIndex); // 刷新颜色
    updateSlotHighlight();

    if (topInfoLabel != nullptr) {
        topInfoLabel->setText(QString("已将“%1”放入槽位 %2").arg(materialName).arg(selectedSlotIndex + 1));
    }
}

// ==================== 9. 减少剂量 ====================
void BrewingPage::onDoseMinusClicked()
{
    if (isBrewing) return;
    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT) return;

    const int index = selectedSlotIndex;
    if (slotMaterials[index].isEmpty()) return;

    if (slotDoses[index] > 1) {
        --slotDoses[index];
        updateSlotDisplay(index);
        updateDoseColor(index); // 刷新颜色
    }
}

// ==================== 10. 增加剂量 ====================
void BrewingPage::onDosePlusClicked()
{
    if (isBrewing) return;
    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT) return;

    const int index = selectedSlotIndex;
    if (slotMaterials[index].isEmpty()) return;

    if (slotDoses[index] < 10) {
        ++slotDoses[index];
        updateSlotDisplay(index);
        updateDoseColor(index); // 刷新颜色
    }
}

// ==================== 11. 开始熬制 ====================
void BrewingPage::startBrewing()
{
    if (isBrewing) return;

    bool hasMaterial = false;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty()) {
            hasMaterial = true;
            if (slotDoses[i] < 1 || slotDoses[i] > 10) {
                if (topInfoLabel != nullptr) topInfoLabel->setText(QString("槽位 %1 的剂量必须在 1～10 之间").arg(i + 1));
                return;
            }
        }
    }

    if (!hasMaterial) {
        if (topInfoLabel != nullptr) topInfoLabel->setText("坩埚是空的，请先放入原料！");
        return;
    }

    totalBrewSeconds = getBrewDuration();
    if (totalBrewSeconds <= 0) return;

    remainingSeconds = totalBrewSeconds;
    isBrewing = true;

    if (brewProgressBar != nullptr) {
        brewProgressBar->setRange(0, 100);
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("熬制中：%p%");
        brewProgressBar->show();
    }

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotBtns[i] != nullptr) slotBtns[i]->setEnabled(false);
        if (minusBtn[i] != nullptr) minusBtn[i]->setEnabled(false);
        if (plusBtn[i] != nullptr) plusBtn[i]->setEnabled(false);
    }
    for (QPushButton *btn : qAsConst(materialBtns)) {
        if (btn != nullptr) btn->setEnabled(false);
    }
    if (startBrewBtn != nullptr) startBrewBtn->setEnabled(false);

    if (topInfoLabel != nullptr) {
        topInfoLabel->setText(QString("正在熬制……剩余 %1 秒").arg(remainingSeconds));
    }

    if (brewTimer != nullptr) brewTimer->start(1000);
}

// ==================== 12. 定时器超时与任务结算 ====================
void BrewingPage::onBrewTimerTimeout()
{
    if (!isBrewing) {
        if (brewTimer != nullptr) brewTimer->stop();
        return;
    }

    --remainingSeconds;
    if (remainingSeconds < 0) remainingSeconds = 0;

    if (brewProgressBar != nullptr && totalBrewSeconds > 0) {
        const int elapsedSeconds = totalBrewSeconds - remainingSeconds;
        const int progress = elapsedSeconds * 100 / totalBrewSeconds;
        brewProgressBar->setValue(progress);
    }

    if (topInfoLabel != nullptr) {
        topInfoLabel->setText(QString("正在熬制……剩余 %1 秒").arg(remainingSeconds));
    }

    if (remainingSeconds > 0) return;

    if (brewTimer != nullptr) brewTimer->stop();
    isBrewing = false;

    const bool success = checkRecipe();
    const QString recipeId = QString("task_%1").arg(currentTaskId);
    emit potionBrewed(recipeId, success);

    if (brewProgressBar != nullptr) {
        brewProgressBar->setValue(100);
        brewProgressBar->setFormat("熬制完成：%p%");
    }

    QString taskName;
    switch (currentTaskId) {
    case 0: taskName = "新手教程"; break;
    case 1: taskName = "任务一"; break;
    case 2: taskName = "任务二"; break;
    default: taskName = QString("任务 %1").arg(currentTaskId); break;
    }

    if (success) {
        ++currentBottleCount;
        if (currentBottleCount >= targetBottleCount) {
            if (topInfoLabel != nullptr) topInfoLabel->setText(QString("%1 任务完成！").arg(taskName));

            // 达到目标瓶数，禁用所有操作按钮
            for (int i = 0; i < SLOT_COUNT; ++i) {
                if (slotBtns[i] != nullptr) slotBtns[i]->setEnabled(false);
                if (minusBtn[i] != nullptr) minusBtn[i]->setEnabled(false);
                if (plusBtn[i] != nullptr) plusBtn[i]->setEnabled(false);
            }
            for (QPushButton *btn : qAsConst(materialBtns)) {
                if (btn != nullptr) btn->setEnabled(false);
            }
            if (startBrewBtn != nullptr) startBrewBtn->setEnabled(false);

            emit taskFinished(currentTaskId, 3);
            return; // 任务完成直接返回，不执行后续的清空槽位
        } else {
            if (topInfoLabel != nullptr) {
                topInfoLabel->setText(QString("%1 / 目标: %2/%3").arg(taskName).arg(currentBottleCount).arg(targetBottleCount));
            }
        }
    } else {
        // 失败时的精准报错
        if (currentTaskId == 2) {
            // 检查是否是因为顺序反了（放了艾草在第一个，水仙根粉在第二个）
            if (slotMaterials[0] == "艾草" && slotMaterials[1] == "水仙根粉") {
                topInfoLabel->setText("熬制失败！顺序错了（必须先加水仙根，再加艾草）");
            } else {
                topInfoLabel->setText("熬制失败！剂量不对或材料不对");
            }
        } else {
            topInfoLabel->setText("熬制失败！请检查原料和剂量");
        }
    }

    // 核心修复：成功(未满)或失败都清空槽位，方便做下一瓶
    clearSlots();

    // 未完全完成时恢复操作按钮
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotBtns[i] != nullptr) slotBtns[i]->setEnabled(true);
        if (minusBtn[i] != nullptr) minusBtn[i]->setEnabled(true);
        if (plusBtn[i] != nullptr) plusBtn[i]->setEnabled(true);
    }
    for (QPushButton *btn : qAsConst(materialBtns)) {
        if (btn != nullptr) btn->setEnabled(true);
    }
    if (startBrewBtn != nullptr) startBrewBtn->setEnabled(true);
}

// ==================== 13. 设置当前任务 ====================
void BrewingPage::setupTask(int taskId)
{
    if (brewTimer != nullptr) brewTimer->stop();

    isBrewing = false;
    currentTaskId = taskId;
    remainingSeconds = 0;
    totalBrewSeconds = 0;
    selectedSlotIndex = -1;
    currentBottleCount = 0;

    switch (currentTaskId) {
    case 0: targetBottleCount = 1; break;
    case 1: targetBottleCount = 4; break;
    case 2: targetBottleCount = 5; break;
    default: targetBottleCount = 1; break;
    }

    clearSlots();

    QString taskName;
    switch (currentTaskId) {
    case 0: taskName = "新手教程"; break;
    case 1: taskName = "任务一"; break;
    case 2: taskName = "任务二"; break;
    default: taskName = QString("任务 %1").arg(currentTaskId); break;
    }

    if (topInfoLabel != nullptr) {
        topInfoLabel->setText(QString("%1 / 目标: %2/%3").arg(taskName).arg(currentBottleCount).arg(targetBottleCount));
    }

    if (brewProgressBar != nullptr) {
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("%p%");
        brewProgressBar->hide();
    }

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotBtns[i] != nullptr) slotBtns[i]->setEnabled(true);
        if (minusBtn[i] != nullptr) minusBtn[i]->setEnabled(true);
        if (plusBtn[i] != nullptr) plusBtn[i]->setEnabled(true);
    }
    for (QPushButton *btn : qAsConst(materialBtns)) {
        if (btn != nullptr) btn->setEnabled(true);
    }
    if (startBrewBtn != nullptr) startBrewBtn->setEnabled(true);

    updateSlotHighlight();
}

// ==================== 14. 更新槽位高亮状态 ====================
void BrewingPage::updateSlotHighlight()
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotBtns[i] == nullptr) continue;
        if (i == selectedSlotIndex) {
            slotBtns[i]->setStyleSheet(
                "QPushButton { background-color: rgba(210, 180, 140, 100); color: #5C3317; border: 2px solid #8B4513; border-radius: 8px; }"
                );
        } else {
            slotBtns[i]->setStyleSheet(
                "QPushButton { background-color: transparent; color: #5C3317; border: 1px dashed #8B4513; border-radius: 8px; }"
                "QPushButton:hover { background-color: rgba(210, 180, 140, 80); }"
                );
        }
    }
}

// ==================== 15. 更新指定槽位显示 ====================
void BrewingPage::updateSlotDisplay(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT) return;
    if (slotBtns[slotIndex] == nullptr || doseLabel[slotIndex] == nullptr) return;

    if (slotMaterials[slotIndex].isEmpty()) {
        slotBtns[slotIndex]->setText(QString("槽位 %1\n未放入材料").arg(slotIndex + 1));
        slotDoses[slotIndex] = 0;
        doseLabel[slotIndex]->setText("0");
    } else {
        slotBtns[slotIndex]->setText(QString("槽位 %1\n%2").arg(slotIndex + 1).arg(slotMaterials[slotIndex]));
        doseLabel[slotIndex]->setText(QString::number(slotDoses[slotIndex]));
    }
}

// ==================== 16. 更新剂量颜色 ====================
void BrewingPage::updateDoseColor(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT || doseLabel[slotIndex] == nullptr) return;
    if (slotMaterials[slotIndex].isEmpty()) return;

    int dose = slotDoses[slotIndex];
    int minValid = 1;
    int maxValid = 10;

    // 设定范围
    if (currentTaskId == 0) {
        if (slotMaterials[slotIndex] == "萤火虫粉") { minValid = 3; maxValid = 3; }
    }
    else if (currentTaskId == 1) {
        if (slotMaterials[slotIndex] == "蛇牙") { minValid = 3; maxValid = 3; }
        if (slotMaterials[slotIndex] == "豪猪刺") { minValid = 2; maxValid = 2; }
    }
    else if (currentTaskId == 2) {
        // 任务二的"荨麻"是范围(2-4)，此时只要在这个范围内就不会红
        if (slotMaterials[slotIndex] == "荨麻") { minValid = 2; maxValid = 4; }
        if (slotMaterials[slotIndex] == "蠕虫") { minValid = 1; maxValid = 1; }
        if (slotMaterials[slotIndex] == "水仙根粉") { minValid = 2; maxValid = 2; }
        if (slotMaterials[slotIndex] == "艾草") { minValid = 1; maxValid = 2; }
    }

    // 只有不在范围内才变红
    if (dose < minValid || dose > maxValid) {
        doseLabel[slotIndex]->setStyleSheet("QLabel { background-color: transparent; color: red; border: none; }");
    } else {
        doseLabel[slotIndex]->setStyleSheet("QLabel { background-color: transparent; color: #4A2E15; border: none; }");
    }
}

// ==================== 17. 清空所有槽位 ====================
void BrewingPage::clearSlots()
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        slotMaterials[i].clear();
        slotDoses[i] = 0;
        updateSlotDisplay(i);
    }
    selectedSlotIndex = -1;
    updateSlotHighlight();
}

// ==================== 18. 获取熬制时长 ====================
int BrewingPage::getBrewDuration() const
{
    switch (currentTaskId) {
    case 0: return 5;
    case 1: return 10;
    case 2: return 15;
    default: return 10;
    }
}

// ==================== 19. 配方检查 ====================
bool BrewingPage::checkRecipe() const
{
    int activeSlots = 0;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty()) ++activeSlots;
    }
    if (activeSlots == 0) return false;

    // 教程：萤火虫粉 × 3
    if (currentTaskId == 0) {
        if (activeSlots != 1) return false;
        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i] == "萤火虫粉" && slotDoses[i] == 3) return true;
        }
        return false;
    }

    // 任务一：蛇牙 × 3 + 豪猪刺 × 2
    if (currentTaskId == 1) {
        if (activeSlots != 2) return false;
        bool hasSnakeFang = false;
        bool hasPorcupine = false;
        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i] == "蛇牙" && slotDoses[i] == 3) hasSnakeFang = true;
            if (slotMaterials[i] == "豪猪刺" && slotDoses[i] == 2) hasPorcupine = true;
        }
        return (hasSnakeFang && hasPorcupine);
    }

    // 任务二：包含两种药水的判定
    if (currentTaskId == 2) {
        // 1. 判定是否为遗忘药水（荨麻 × 2~4 + 蠕虫 × 1）无顺序要求
        bool isForgetfulness = false;
        if (activeSlots == 2) {
            bool hasNettle = false;
            bool hasWorm = false;
            for (int i = 0; i < SLOT_COUNT; ++i) {
                if (slotMaterials[i] == "荨麻" && slotDoses[i] >= 2 && slotDoses[i] <= 4) hasNettle = true;
                if (slotMaterials[i] == "蠕虫" && slotDoses[i] == 1) hasWorm = true;
            }
            if (hasNettle && hasWorm) isForgetfulness = true;
        }

        // 2. 判定是否为伸缩药水（水仙根粉 × 2 + 艾草 × 1~2）【必须严格按顺序】
        bool isShrinking = false;
        if (activeSlots == 2) {
            int firstSlot = -1, secondSlot = -1;
            for (int i = 0; i < SLOT_COUNT; ++i) {
                if (!slotMaterials[i].isEmpty()) {
                    if (firstSlot == -1) firstSlot = i;
                    else secondSlot = i;
                }
            }

            if (firstSlot != -1 && secondSlot != -1) {
                if (slotMaterials[firstSlot] == "水仙根粉" && slotDoses[firstSlot] == 2 &&
                    slotMaterials[secondSlot] == "艾草" && slotDoses[secondSlot] >= 1 && slotDoses[secondSlot] <= 2) {
                    isShrinking = true;
                }
            }
        }

        return (isForgetfulness || isShrinking);
    }

    return false;
}