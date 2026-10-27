#include "brewingpage.h"

#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QFont>
#include <QDebug>
#include <QHideEvent>
#include <QShowEvent>
#include <QtGlobal>
#include <algorithm>

// ==================== 1. 构造函数 ====================

BrewingPage::BrewingPage(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("魔药熬制");

    setStyleSheet(
        "QWidget { background-color: transparent; "
        "color: #5C3317; font-family: 'Microsoft YaHei'; }"
        );

    // 顶部任务信息
    topInfoLabel = new QLabel(this);
    topInfoLabel->setGeometry(250, 15, 780, 45);
    topInfoLabel->setAlignment(Qt::AlignCenter);
    topInfoLabel->setFont(QFont("Microsoft YaHei", 16, QFont::Bold));
    topInfoLabel->setStyleSheet(
        "QLabel { background-color: transparent; "
        "color: #4A2E15; border: none; }"
        );

    // 右上角导航
    const QString navNames[3] = {"菜单", "任务", "对话"};

    for (int i = 0; i < 3; ++i) {
        navBtns[i] = new QPushButton(navNames[i], this);
        navBtns[i]->setGeometry(1200, 20 + i * 65, 50, 50);
        navBtns[i]->setStyleSheet(
            "QPushButton { background-color: transparent; color: #4A2E15; "
            "border: 2px solid #8B4513; border-radius: 25px; "
            "font-size: 12px; font-weight: bold; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
            );
    }

    connect(navBtns[0], &QPushButton::clicked,
            this, &BrewingPage::navMenuClicked);
    connect(navBtns[1], &QPushButton::clicked,
            this, &BrewingPage::navTaskClicked);
    connect(navBtns[2], &QPushButton::clicked,
            this, &BrewingPage::navDialogClicked);

    // 原料 ID 与界面名称映射
    materialIds = {
        "firefly_powder",
        "snake_fang",
        "porcupine_quill",
        "nettle",
        "worm",
        "daffodil_root",
        "wormwood"
    };

    materialNames = {
        "萤火虫粉",
        "蛇牙",
        "豪猪刺",
        "荨麻",
        "蠕虫",
        "水仙根粉",
        "艾草"
    };

    const int matCount = materialNames.size();
    const int matW = 110;
    const int matH = 80;
    const int matGap = 15;

    const int totalMatWidth =
        matCount * matW + (matCount - 1) * matGap;

    const int matStartX = (1280 - totalMatWidth) / 2;

    for (int i = 0; i < matCount; ++i) {
        QPushButton *btn = new QPushButton(materialNames[i], this);

        btn->setGeometry(
            matStartX + i * (matW + matGap),
            110,
            matW,
            matH
            );

        btn->setStyleSheet(
            "QPushButton { background-color: transparent; "
            "border: 2px dashed #8B4513; border-radius: 10px; "
            "font-size: 15px; font-weight: bold; }"
            "QPushButton:hover { background-color: rgba(210, 180, 140, 80); "
            "border: 2px solid #8B4513; }"
            );

        materialBtns.append(btn);

        const QString materialId = materialIds[i];

        connect(btn, &QPushButton::clicked, this,
                [this, materialId]() {
                    onMaterialClicked(materialId);
                });
    }

    // 四个操作槽
    const int slotW = 150;
    const int slotH = 100;
    const int slotGap = 40;

    const int totalSlotWidth =
        SLOT_COUNT * slotW + (SLOT_COUNT - 1) * slotGap;

    const int slotStartX = (1280 - totalSlotWidth) / 2;
    const int slotY = 250;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        slotBtns[i] = new QPushButton(this);

        slotBtns[i]->setGeometry(
            slotStartX + i * (slotW + slotGap),
            slotY,
            slotW,
            slotH
            );

        slotBtns[i]->setFont(QFont("Microsoft YaHei", 14));

        connect(slotBtns[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onSlotClicked();
        });

        // 右键槽位可清空该槽位及其后续槽位，避免配方顺序错乱。
        slotBtns[i]->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(slotBtns[i], &QWidget::customContextMenuRequested,
                this, [this, i](const QPoint &pos) {
                    if (isBrewing)
                        return;

                    if (slotMaterials[i].isEmpty()) {
                        if (topInfoLabel)
                            topInfoLabel->setText(
                                QString("槽位 %1 当前为空").arg(i + 1)
                                );
                        return;
                    }

                    QMenu menu(this);
                    QAction *clearAction =
                        menu.addAction(QStringLiteral("清空该槽位"));

                    QAction *chosen =
                        menu.exec(slotBtns[i]->mapToGlobal(pos));

                    if (chosen != clearAction)
                        return;

                    for (int j = i; j < SLOT_COUNT; ++j) {
                        slotMaterials[j].clear();
                        slotDoses[j] = 0;
                        stirCounts[j] = 0;
                        updateSlotDisplay(j);
                    }

                    resetStirProgressFrom(i);

                    selectedSlotIndex = firstEmptySlot();
                    if (selectedSlotIndex >= SLOT_COUNT)
                        selectedSlotIndex = -1;

                    updateSlotHighlight();

                    if (topInfoLabel)
                        topInfoLabel->setText(
                            QString("已清空槽位 %1 及其后续槽位").arg(i + 1)
                            );
                });

        minusBtn[i] = new QPushButton("-", this);

        minusBtn[i]->setGeometry(
            slotStartX + i * (slotW + slotGap),
            slotY + slotH + 10,
            40,
            40
            );

        minusBtn[i]->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));

        connect(minusBtn[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onDoseMinusClicked();
        });

        doseLabel[i] = new QLabel("0", this);

        doseLabel[i]->setGeometry(
            slotStartX + i * (slotW + slotGap) + 45,
            slotY + slotH + 10,
            60,
            40
            );

        doseLabel[i]->setAlignment(Qt::AlignCenter);
        doseLabel[i]->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));

        plusBtn[i] = new QPushButton("+", this);

        plusBtn[i]->setGeometry(
            slotStartX + i * (slotW + slotGap) + 110,
            slotY + slotH + 10,
            40,
            40
            );

        plusBtn[i]->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));

        connect(plusBtn[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onDosePlusClicked();
        });

        slotMaterials[i].clear();
        slotDoses[i] = 0;
        stirCounts[i] = 0;

        updateSlotDisplay(i);
    }

    for (int i = 0; i < SLOT_COUNT; ++i) {
        minusBtn[i]->setStyleSheet(
            "QPushButton { background-color: transparent; "
            "border: 1px solid #8B4513; border-radius: 20px; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
            );

        plusBtn[i]->setStyleSheet(
            "QPushButton { background-color: transparent; "
            "border: 1px solid #8B4513; border-radius: 20px; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
            );
    }

    // 搅拌按钮
    stirBtn = new QPushButton("搅拌", this);
    stirBtn->setGeometry(310, 520, 120, 120);
    stirBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
    stirBtn->setStyleSheet(
        "QPushButton { background-color: transparent; color: #8B4513; "
        "border: 4px solid #8B4513; border-radius: 60px; }"
        "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
        "QPushButton:disabled { color: #A9A9A9; border-color: #A9A9A9; }"
        );

    connect(stirBtn, &QPushButton::clicked,
            this, &BrewingPage::onStirClicked);

    // 开始熬制按钮
    startBrewBtn = new QPushButton("开始\n熬制", this);
    startBrewBtn->setGeometry(150, 520, 120, 120);
    startBrewBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
    startBrewBtn->setStyleSheet(
        "QPushButton { background-color: transparent; color: #8B4513; "
        "border: 4px solid #8B4513; border-radius: 60px; }"
        "QPushButton:hover { background-color: rgba(139, 69, 19, 50); }"
        "QPushButton:disabled { color: #A9A9A9; border-color: #A9A9A9; }"
        );

    connect(startBrewBtn, &QPushButton::clicked,
            this, &BrewingPage::startBrewing);

    // 进度条
    brewProgressBar = new QProgressBar(this);
    brewProgressBar->setGeometry(390, 650, 500, 30);
    brewProgressBar->setRange(0, 100);
    brewProgressBar->setValue(0);
    brewProgressBar->setTextVisible(true);
    brewProgressBar->setFormat("%p%");
    brewProgressBar->setStyleSheet(
        "QProgressBar { background-color: transparent; color: #4A2E15; "
        "border: 2px solid #8B4513; border-radius: 15px; "
        "text-align: center; font-weight: bold; }"
        "QProgressBar::chunk { background-color: rgba(139, 69, 19, 180); "
        "border-radius: 12px; }"
        );
    brewProgressBar->hide();

    // 倒计时
    brewTimer = new QTimer(this);
    brewTimer->setInterval(1000);

    connect(brewTimer, &QTimer::timeout,
            this, &BrewingPage::onBrewTimerTimeout);

    setupTask(0);
}

// ==================== 2. 设置任务 ====================

void BrewingPage::setupTask(int taskId)
{
    if (brewTimer)
        brewTimer->stop();

    isBrewing = false;
    isPaused = false;

    currentTaskId = taskId;
    remainingSeconds = 0;
    totalBrewSeconds = 0;
    selectedSlotIndex = -1;

    recipeProgress.clear();

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets)
        recipeProgress.insert(target.first, 0);

    clearSlots();

    if (brewProgressBar) {
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("%p%");
        brewProgressBar->hide();
    }

    setOperationEnabled(true);
    updateTaskProgressLabel();
    updateSlotHighlight();
}

// ==================== 3. 切页暂停与恢复 ====================

void BrewingPage::pauseBrewing()
{
    if (!isBrewing)
        return;

    if (brewTimer)
        brewTimer->stop();

    isPaused = true;

    if (topInfoLabel) {
        topInfoLabel->setText(
            QString("熬制已暂停，剩余 %1 秒").arg(remainingSeconds)
            );
    }
}

void BrewingPage::hideEvent(QHideEvent *event)
{
    pauseBrewing();
    QWidget::hideEvent(event);
}

void BrewingPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    if (isBrewing && isPaused && remainingSeconds > 0) {
        isPaused = false;

        if (brewTimer)
            brewTimer->start(1000);

        if (topInfoLabel) {
            topInfoLabel->setText(
                QString("正在熬制……剩余 %1 秒").arg(remainingSeconds)
                );
        }
    }
}

// ==================== 4. 点击槽位 ====================

void BrewingPage::onSlotClicked()
{
    if (isBrewing)
        return;

    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT)
        return;

    updateSlotHighlight();

    if (topInfoLabel) {
        topInfoLabel->setText(
            QString("已选槽位 %1").arg(selectedSlotIndex + 1)
            );
    }
}

// ==================== 5. 添加原料 ====================

void BrewingPage::onMaterialClicked(const QString &materialId)
{
    if (isBrewing)
        return;

    if (materialId.isEmpty())
        return;

    // 未手动选择槽位时，自动使用第一个空槽位。
    int index = selectedSlotIndex;
    if (index < 0 || index >= SLOT_COUNT)
        index = firstEmptySlot();

    if (index < 0 || index >= SLOT_COUNT) {
        if (topInfoLabel) {
            topInfoLabel->setText(
                "所有槽位都已放满，请右键槽位清空后再操作"
                );
        }
        return;
    }

    // 已占用槽位不允许直接覆盖，必须先右键清空。
    if (!slotMaterials[index].isEmpty()) {
        const Recipe candidate = findPartialRecipe();

        for (const StirStep &step : candidate.stirSteps) {
            if (step.afterSlot == index &&
                stirCounts[index] < step.times) {
                if (topInfoLabel) {
                    topInfoLabel->setText(
                        "请先完成当前槽位的搅拌步骤！"
                        );
                }
                return;
            }
        }

        if (topInfoLabel) {
            topInfoLabel->setText(
                "当前槽位已有材料，请右键槽位选择‘清空该槽位’后再放入新材料。"
                );
        }
        return;
    }

    // 检查当前材料是否已经组成完整配方。
    int occupiedCount = 0;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty())
            ++occupiedCount;
    }

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        // 已放入的材料数量与配方所需数量一致时，检查材料组合。
        if (recipe.ingredients.size() != occupiedCount)
            continue;

        bool ingredientsMatch = true;

        for (int i = 0; i < SLOT_COUNT; ++i) {
            const QString expectedMaterial =
                (i < recipe.ingredients.size())
                    ? recipe.ingredients[i].id
                    : QString();

            if (slotMaterials[i] != expectedMaterial) {
                ingredientsMatch = false;
                break;
            }
        }

        if (ingredientsMatch) {
            if (topInfoLabel) {
                topInfoLabel->setText(
                    "当前配方材料已齐，请点击开始熬制"
                    );
            }
            return;
        }
    }

    // 检查能否向下一个槽位放入材料。
    if (!canPlaceNextIngredient(index)) {
        // 如果 canPlaceNextIngredient() 内部原本使用弹窗，
        // 也需要将其中的弹窗改为 topInfoLabel 提示。
        return;
    }

    // 放入材料。
    slotMaterials[index] = materialId;
    slotDoses[index] = 1;
    stirCounts[index] = 0;

    updateSlotDisplay(index);
    updateDoseColor(index);

    // 自动选中下一个空槽位；没有空槽位时取消选中。
    selectedSlotIndex = firstEmptySlot();
    if (selectedSlotIndex >= SLOT_COUNT)
        selectedSlotIndex = -1;

    updateSlotHighlight();

    if (topInfoLabel) {
        topInfoLabel->setText(
            QString("已将‘%1’放入槽位 %2")
                .arg(materialDisplayName(materialId))
                .arg(index + 1)
            );
    }
}

bool BrewingPage::canPlaceNextIngredient(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT)
        return false;

    if (slotIndex != firstEmptySlot()) {
        if (topInfoLabel)
            topInfoLabel->setText(
                "请按槽位顺序放入原料，不能跳过前面的槽位！"
                );
        return false;
    }

    if (!slotMaterials[slotIndex].isEmpty()) {
        if (topInfoLabel)
            topInfoLabel->setText(
                "当前槽位已有材料，请右键清空后再操作。"
                );
        return false;
    }

    const Recipe candidate = findPartialRecipe();

    if (candidate.id.isEmpty()) {
        if (topInfoLabel)
            topInfoLabel->setText(
                "当前材料组合无法匹配任务配方，请清空错误槽位后重试。"
                );
        return false;
    }

    // 无论槽位是否被手动选中，所有前序槽位都必须完成规定的搅拌。
    for (int i = 0; i < slotIndex; ++i) {
        if (slotMaterials[i].isEmpty()) {
            if (topInfoLabel)
                topInfoLabel->setText(
                    "请按槽位顺序放入原料，不能跳过前面的槽位！"
                    );
            return false;
        }

        for (const StirStep &step : candidate.stirSteps) {
            if (step.afterSlot == i && stirCounts[i] < step.times) {
                if (topInfoLabel)
                    topInfoLabel->setText(
                        "请先完成前序槽位的搅拌，才能继续！"
                        );
                return false;
            }
        }
    }

    return true;
}

// ==================== 6. 剂量调整 ====================

void BrewingPage::onDoseMinusClicked()
{
    if (isBrewing)
        return;

    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT)
        return;

    const int index = selectedSlotIndex;

    if (slotMaterials[index].isEmpty() || slotDoses[index] <= 1)
        return;

    --slotDoses[index];

    clearSlotsAfter(index);
    resetStirProgressFrom(index);

    updateSlotDisplay(index);
    updateDoseColor(index);
    updateTaskProgressLabel();
}

void BrewingPage::onDosePlusClicked()
{
    if (isBrewing)
        return;

    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT)
        return;

    const int index = selectedSlotIndex;

    if (slotMaterials[index].isEmpty() || slotDoses[index] >= 10)
        return;

    ++slotDoses[index];

    clearSlotsAfter(index);
    resetStirProgressFrom(index);

    updateSlotDisplay(index);
    updateDoseColor(index);
    updateTaskProgressLabel();
}

// ==================== 7. 搅拌 ====================

void BrewingPage::onStirClicked()
{
    if (isBrewing)
        return;

    const int lastSlot = lastOccupiedSlot();

    if (lastSlot < 0) {
        if (topInfoLabel)
            topInfoLabel->setText("请先放入原料，再进行搅拌");
        return;
    }

    const Recipe candidate = findPartialRecipe();

    if (candidate.id.isEmpty()) {
        if (topInfoLabel)
            topInfoLabel->setText("当前材料组合无法匹配任务配方");
        return;
    }

    const StirStep *requiredStep = nullptr;

    for (const StirStep &step : candidate.stirSteps) {
        if (step.afterSlot == lastSlot) {
            requiredStep = &step;
            break;
        }
    }

    if (!requiredStep) {
        if (topInfoLabel)
            topInfoLabel->setText("当前步骤不需要搅拌");
        return;
    }

    if (requiredStep->times <= 0) {
        if (topInfoLabel)
            topInfoLabel->setText("当前搅拌步骤已完成");
        return;
    }

    if (stirCounts[lastSlot] < requiredStep->times)
        ++stirCounts[lastSlot];

    if (stirCounts[lastSlot] >= requiredStep->times) {
        if (topInfoLabel) {
            topInfoLabel->setText(
                QString("槽位 %1 的搅拌已完成，可以继续下一步")
                    .arg(lastSlot + 1)
                );
        }
    } else {
        if (topInfoLabel) {
            topInfoLabel->setText(
                QString("槽位 %1：已搅拌 %2/%3 次")
                    .arg(lastSlot + 1)
                    .arg(stirCounts[lastSlot])
                    .arg(requiredStep->times)
                );
        }
    }
}

// ==================== 8. 开始熬制 ====================

void BrewingPage::startBrewing()
{
    if (isBrewing)
        return;

    bool hasMaterial = false;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty()) {
            hasMaterial = true;

            if (slotDoses[i] < 1 || slotDoses[i] > 10) {
                if (topInfoLabel) {
                    topInfoLabel->setText(
                        QString("槽位 %1 的剂量必须在 1～10 之间")
                            .arg(i + 1)
                        );
                }
                return;
            }
        }
    }

    if (!hasMaterial) {
        if (topInfoLabel)
            topInfoLabel->setText("坩埚是空的，请先放入原料！");
        return;
    }

    // 必须先通过完整配方校验，才能进入倒计时。
    QString recipeId;

    if (!checkRecipe(recipeId)) {
        if (topInfoLabel)
            topInfoLabel->setText("当前材料与配方不符，无法熬制");
        return;
    }

    totalBrewSeconds = getBrewDuration();

    if (totalBrewSeconds <= 0) {
        if (topInfoLabel)
            topInfoLabel->setText("无法读取当前配方的熬制时长");
        return;
    }

    remainingSeconds = totalBrewSeconds;
    isBrewing = true;
    isPaused = false;

    if (brewProgressBar) {
        brewProgressBar->setRange(0, 100);
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("熬制中：%p%");
        brewProgressBar->show();
    }

    setOperationEnabled(false);

    if (topInfoLabel) {
        topInfoLabel->setText(
            QString("正在熬制……剩余 %1 秒").arg(remainingSeconds)
            );
    }

    if (brewTimer)
        brewTimer->start(1000);
}

// ==================== 9. 倒计时及结算 ====================

void BrewingPage::onBrewTimerTimeout()
{
    if (!isBrewing) {
        if (brewTimer)
            brewTimer->stop();
        return;
    }

    --remainingSeconds;

    if (remainingSeconds < 0)
        remainingSeconds = 0;

    if (brewProgressBar && totalBrewSeconds > 0) {
        const int elapsed = totalBrewSeconds - remainingSeconds;
        const int progress = elapsed * 100 / totalBrewSeconds;
        brewProgressBar->setValue(progress);
    }

    if (topInfoLabel) {
        topInfoLabel->setText(
            QString("正在熬制……剩余 %1 秒").arg(remainingSeconds)
            );
    }

    if (remainingSeconds > 0)
        return;

    if (brewTimer)
        brewTimer->stop();

    isBrewing = false;
    isPaused = false;

    QString recipeId;
    const bool success = checkRecipe(recipeId);

    emit potionBrewed(recipeId, success);

    if (brewProgressBar) {
        brewProgressBar->setValue(100);
        brewProgressBar->setFormat("熬制完成：%p%");
    }

    if (success) {
        const TaskDef task =
            GameData::instance().taskById(currentTaskId);

        bool targetFound = false;
        int requiredCount = 0;

        for (const auto &target : task.targets) {
            if (target.first == recipeId) {
                targetFound = true;
                requiredCount = target.second;
                break;
            }
        }

        if (targetFound &&
            recipeProgress.value(recipeId, 0) < requiredCount) {
            recipeProgress[recipeId] =
                recipeProgress.value(recipeId, 0) + 1;
        }

        updateTaskProgressLabel();

        if (isTaskComplete()) {
            if (topInfoLabel) {
                topInfoLabel->setText(
                    QString("%1：所有药水目标均已完成！").arg(task.name)
                    );
            }

            // 完成任务时清空最后一锅。
            clearSlots();

            setOperationEnabled(false);

            emit taskFinished(currentTaskId, 3);
            return;
        }

        const Recipe brewedRecipe =
            GameData::instance().recipeById(recipeId);

        if (topInfoLabel) {
            topInfoLabel->setText(
                QString("成功制作：%1").arg(brewedRecipe.name)
                );
        }
    } else {
        if (topInfoLabel) {
            topInfoLabel->setText(
                "熬制失败！请检查材料、槽位、剂量和搅拌步骤"
                );
        }
    }

    clearSlots();
    setOperationEnabled(true);
    updateTaskProgressLabel();

    if (brewProgressBar) {
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("%p%");
        brewProgressBar->hide();
    }
}

// ==================== 10. 配方数据查询 ====================

Recipe BrewingPage::findPartialRecipe() const
{
    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        if (recipe.id.isEmpty())
            continue;

        bool matches = true;

        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i].isEmpty())
                continue;

            bool foundRule = false;

            for (const IngredientRule &rule : recipe.ingredients) {
                if (rule.slotIndex == i &&
                    rule.id == slotMaterials[i]) {
                    foundRule = true;
                    break;
                }
            }

            if (!foundRule) {
                matches = false;
                break;
            }
        }

        if (matches)
            return recipe;
    }

    return Recipe{};
}

QString BrewingPage::identifyRecipeId() const
{
    QStringList actualMaterials;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty())
            actualMaterials.append(slotMaterials[i]);
    }

    if (actualMaterials.isEmpty())
        return QString();

    std::sort(actualMaterials.begin(), actualMaterials.end());

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        if (recipe.id.isEmpty())
            continue;

        QStringList expectedMaterials;

        for (const IngredientRule &rule : recipe.ingredients)
            expectedMaterials.append(rule.id);

        std::sort(expectedMaterials.begin(), expectedMaterials.end());

        if (actualMaterials == expectedMaterials)
            return recipe.id;
    }

    return QString();
}

bool BrewingPage::checkRecipe(QString &recipeId) const
{
    recipeId.clear();

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    int activeSlots = 0;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty())
            ++activeSlots;
    }

    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        if (recipe.id.isEmpty())
            continue;

        if (activeSlots != recipe.ingredients.size())
            continue;

        bool ingredientsMatch = true;

        for (const IngredientRule &rule : recipe.ingredients) {
            if (rule.slotIndex < 0 ||
                rule.slotIndex >= SLOT_COUNT) {
                ingredientsMatch = false;
                break;
            }

            const int slot = rule.slotIndex;

            if (slotMaterials[slot] != rule.id ||
                slotDoses[slot] < rule.minDose ||
                slotDoses[slot] > rule.maxDose) {
                ingredientsMatch = false;
                break;
            }
        }

        if (!ingredientsMatch)
            continue;

        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i].isEmpty())
                continue;

            bool slotBelongsToRecipe = false;

            for (const IngredientRule &rule : recipe.ingredients) {
                if (rule.slotIndex == i &&
                    rule.id == slotMaterials[i]) {
                    slotBelongsToRecipe = true;
                    break;
                }
            }

            if (!slotBelongsToRecipe) {
                ingredientsMatch = false;
                break;
            }
        }

        if (!ingredientsMatch)
            continue;

        bool stirringMatches = true;

        for (const StirStep &step : recipe.stirSteps) {
            if (step.afterSlot < 0 ||
                step.afterSlot >= SLOT_COUNT) {
                continue;
            }

            if (stirCounts[step.afterSlot] < step.times) {
                stirringMatches = false;
                break;
            }
        }

        if (!stirringMatches)
            continue;

        recipeId = recipe.id;
        return true;
    }

    // 校验失败时尝试识别玩家实际使用的配方，
    // 让失败信号仍能携带配方 ID（如果材料集合可识别）。
    recipeId = identifyRecipeId();
    return false;
}

int BrewingPage::getBrewDuration() const
{
    const QString recipeId = identifyRecipeId();

    if (!recipeId.isEmpty()) {
        const Recipe recipe =
            GameData::instance().recipeById(recipeId);

        if (!recipe.id.isEmpty() && recipe.brewSeconds > 0)
            return recipe.brewSeconds;
    }

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    if (!task.targets.isEmpty()) {
        const Recipe fallback =
            GameData::instance().recipeById(task.targets.first().first);

        if (!fallback.id.isEmpty() && fallback.brewSeconds > 0)
            return fallback.brewSeconds;
    }

    return 0;
}

// ==================== 11. 剂量颜色 ====================

void BrewingPage::updateDoseColor(int slotIndex)
{
    if (slotIndex < 0 ||
        slotIndex >= SLOT_COUNT ||
        doseLabel[slotIndex] == nullptr) {
        return;
    }

    const QString normalStyle =
        "QLabel { background-color: transparent; "
        "color: #4A2E15; border: none; }";

    const QString invalidStyle =
        "QLabel { background-color: transparent; "
        "color: red; border: none; }";

    if (slotMaterials[slotIndex].isEmpty()) {
        doseLabel[slotIndex]->setStyleSheet(normalStyle);
        return;
    }

    bool hasRule = false;
    bool doseValid = false;

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        for (const IngredientRule &rule : recipe.ingredients) {
            if (rule.slotIndex != slotIndex ||
                rule.id != slotMaterials[slotIndex]) {
                continue;
            }

            hasRule = true;

            if (slotDoses[slotIndex] >= rule.minDose &&
                slotDoses[slotIndex] <= rule.maxDose) {
                doseValid = true;
            }
        }
    }

    doseLabel[slotIndex]->setStyleSheet(
        hasRule && doseValid ? normalStyle : invalidStyle
        );
}

// ==================== 12. 槽位显示与状态 ====================

void BrewingPage::updateSlotDisplay(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT)
        return;

    if (!slotBtns[slotIndex] || !doseLabel[slotIndex])
        return;

    if (slotMaterials[slotIndex].isEmpty()) {
        slotDoses[slotIndex] = 0;

        slotBtns[slotIndex]->setText(
            QString("槽位 %1\n未放入材料").arg(slotIndex + 1)
            );

        doseLabel[slotIndex]->setText("0");
    } else {
        slotBtns[slotIndex]->setText(
            QString("槽位 %1\n%2")
                .arg(slotIndex + 1)
                .arg(materialDisplayName(slotMaterials[slotIndex]))
            );

        doseLabel[slotIndex]->setText(
            QString::number(slotDoses[slotIndex])
            );
    }

    updateDoseColor(slotIndex);
}

void BrewingPage::updateSlotHighlight()
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotBtns[i])
            continue;

        if (i == selectedSlotIndex) {
            slotBtns[i]->setStyleSheet(
                "QPushButton { background-color: rgba(210, 180, 140, 100); "
                "color: #5C3317; border: 2px solid #8B4513; "
                "border-radius: 8px; }"
                );
        } else {
            slotBtns[i]->setStyleSheet(
                "QPushButton { background-color: transparent; "
                "color: #5C3317; border: 1px dashed #8B4513; "
                "border-radius: 8px; }"
                "QPushButton:hover { "
                "background-color: rgba(210, 180, 140, 80); }"
                );
        }
    }
}

void BrewingPage::clearSlots()
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        slotMaterials[i].clear();
        slotDoses[i] = 0;
        stirCounts[i] = 0;

        updateSlotDisplay(i);
    }

    selectedSlotIndex = -1;
    updateSlotHighlight();
}

void BrewingPage::clearSlotsAfter(int slotIndex)
{
    for (int i = slotIndex + 1; i < SLOT_COUNT; ++i) {
        slotMaterials[i].clear();
        slotDoses[i] = 0;

        updateSlotDisplay(i);
    }

    resetStirProgressFrom(slotIndex + 1);
}

void BrewingPage::resetStirProgressFrom(int slotIndex)
{
    for (int i = qMax(0, slotIndex); i < SLOT_COUNT; ++i)
        stirCounts[i] = 0;
}

int BrewingPage::firstEmptySlot() const
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotMaterials[i].isEmpty())
            return i;
    }

    return SLOT_COUNT;
}

int BrewingPage::lastOccupiedSlot() const
{
    for (int i = SLOT_COUNT - 1; i >= 0; --i) {
        if (!slotMaterials[i].isEmpty())
            return i;
    }

    return -1;
}

// ==================== 13. 任务进度 ====================

bool BrewingPage::isRecipeTargetComplete(
    const QString &recipeId) const
{
    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        if (target.first == recipeId) {
            return recipeProgress.value(recipeId, 0) >= target.second;
        }
    }

    return false;
}

bool BrewingPage::isTaskComplete() const
{
    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    if (task.targets.isEmpty())
        return false;

    for (const auto &target : task.targets) {
        if (recipeProgress.value(target.first, 0) < target.second)
            return false;
    }

    return true;
}

void BrewingPage::updateTaskProgressLabel()
{
    if (!topInfoLabel)
        return;

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    if (task.name.isEmpty()) {
        topInfoLabel->setText(
            QString("任务 %1：未找到任务数据").arg(currentTaskId)
            );
        return;
    }

    QStringList progressTexts;

    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        const QString recipeName = recipe.name.isEmpty()
                                       ? target.first
                                       : recipe.name;

        progressTexts.append(
            QString("%1 %2/%3")
                .arg(recipeName)
                .arg(recipeProgress.value(target.first, 0))
                .arg(target.second)
            );
    }

    topInfoLabel->setText(
        QString("%1：%2").arg(task.name, progressTexts.join("  |  "))
        );
}

// ==================== 14. 按钮状态 ====================

void BrewingPage::setOperationEnabled(bool enabled)
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotBtns[i])
            slotBtns[i]->setEnabled(enabled);

        if (minusBtn[i])
            minusBtn[i]->setEnabled(enabled);

        if (plusBtn[i])
            plusBtn[i]->setEnabled(enabled);
    }

    for (QPushButton *btn : materialBtns) {
        if (btn)
            btn->setEnabled(enabled);
    }

    if (stirBtn)
        stirBtn->setEnabled(enabled);

    if (startBrewBtn)
        startBrewBtn->setEnabled(enabled);
}

// ==================== 15. 材料名称映射 ====================

QString BrewingPage::materialDisplayName(
    const QString &materialId) const
{
    for (int i = 0; i < materialIds.size(); ++i) {
        if (materialIds[i] == materialId)
            return materialNames[i];
    }

    return materialId;
}