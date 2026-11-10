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
#include <QCloseEvent>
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

    // 当前任务星级显示
    starLabel = new QLabel(this);
    starLabel->setGeometry(1040, 15, 140, 45);
    starLabel->setAlignment(Qt::AlignCenter);
    starLabel->setFont(QFont("Microsoft YaHei", 22, QFont::Bold));
    starLabel->setStyleSheet(
        "QLabel { background-color: transparent; "
        "color: #C58B18; border: none; }"
        );

    // 搅拌次数提示：放在顶部任务信息下方，不遮挡原料按钮。
    stirHintLabel = new QLabel(this);
    stirHintLabel->setGeometry(450, 65, 380, 32);
    stirHintLabel->setAlignment(Qt::AlignCenter);
    stirHintLabel->setFont(QFont("Microsoft YaHei", 14, QFont::Bold));
    stirHintLabel->setStyleSheet(
        "QLabel { background-color: transparent; "
        "color: #8B4513; border: none; }"
        );
    stirHintLabel->hide();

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

    {
        // 检查所有配方引用的原料是否存在于界面原料列表中。
        const auto recipes = GameData::instance().recipes();

        for (const Recipe &recipe : recipes) {
            for (const IngredientRule &rule : recipe.ingredients) {
                if (!materialIds.contains(rule.id)) {
                    qWarning().noquote()
                    << QString("配方原料配置错误：配方 ID=%1，配方名称=%2，缺失原料 ID=%3")
                            .arg(recipe.id)
                            .arg(recipe.name)
                            .arg(rule.id);
                }
            }
        }
    }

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

    // 重置按钮：独立于各槽位的右键清空功能。
    resetBtn = new QPushButton(QStringLiteral("重置"), this);
    resetBtn->setGeometry(470, 520, 120, 120);

    connect(
        resetBtn,
        &QPushButton::clicked,
        this,
        &BrewingPage::onResetClicked
        );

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

    // 任务提示恢复定时器，避免旧的延迟回调覆盖当前状态文本。
    statusResetTimer = new QTimer(this);
    statusResetTimer->setSingleShot(true);
    connect(statusResetTimer, &QTimer::timeout,
            this, &BrewingPage::updateTaskProgressLabel);

    setupTask(0);
}

// ==================== 2. 设置任务 ====================

void BrewingPage::setupTask(int taskId)
{
    if (statusResetTimer)
        statusResetTimer->stop();

    ++stirHintGeneration;
    if (stirHintLabel)
        stirHintLabel->hide();

    currentTaskStars = qBound(
        0, GameData::instance().save().currentTaskStars, 3);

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

    // 【断点续做】从存档读取进度
    for (const auto &target : task.targets) {
        QString recipeId = target.first;
        int savedProgress = GameData::instance().save().bottleProgress.value(recipeId, 0);
        recipeProgress.insert(recipeId, savedProgress);
    }

    clearSlots();

    if (brewProgressBar) {
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("%p%");
        brewProgressBar->hide();
    }

    setOperationEnabled(true);
    updateTaskProgressLabel();
    updateStarDisplay();

    // 【断点续做】恢复进度后立即检查任务是否已经完成。
    if (isTaskComplete()) {
        if (topInfoLabel) {
            topInfoLabel->setText(
                QString("%1：所有药水目标均已完成！").arg(task.name)
                );
        }

        // 任务已完成，清空该任务对应的存档进度。
        for (const auto &target : task.targets) {
            GameData::instance().save().bottleProgress[target.first] = 0;
        }
        const bool saveSuccess = GameData::instance().saveToDisk();
        if (!saveSuccess && topInfoLabel) {
            topInfoLabel->setText(
                QString("%1\n存档保存失败！").arg(task.name + "：所有药水目标均已完成！")
                );
        }

        clearSlots();
        setOperationEnabled(false);

        // 延迟发射信号，避免 setupTask 调用期间切换页面。
        QTimer::singleShot(0, this, [this]() {
            emit taskFinished(currentTaskId, currentTaskStars);
        });
        return;
    }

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

void BrewingPage::closeEvent(QCloseEvent *event)
{
    event->ignore();
    emit requestClose();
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
    if (statusResetTimer)
        statusResetTimer->stop();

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

    // 检查目标槽位及材料是否满足放置条件。
    // 此处不再进行配方匹配或搅拌步骤校验。
    if (!canPlaceNextIngredient(index, materialId))
        return;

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

// 检查材料是否已经放入其他槽位。
bool BrewingPage::isMaterialAlreadyPlaced(
    const QString &materialId,
    int excludeSlotIndex
    ) const
{
    if (materialId.isEmpty())
        return false;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (i == excludeSlotIndex)
            continue;

        if (slotMaterials[i] == materialId)
            return true;
    }

    return false;
}

bool BrewingPage::canPlaceNextIngredient(int slotIndex, const QString &materialId)
{
    // 防线 1：槽位索引必须有效。
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT)
        return false;

    // 防线 2：目标槽位必须为空，不能覆盖已有材料。
    if (!slotMaterials[slotIndex].isEmpty()) {
        if (topInfoLabel) {
            topInfoLabel->setText(
                "当前槽位已有材料，请右键清空后再操作。"
                );
        }
        return false;
    }

    // 防线 3：同一种材料不能重复放入不同槽位。
    if (isMaterialAlreadyPlaced(materialId, slotIndex)) {
        if (topInfoLabel) {
            topInfoLabel->setText(
                "该材料已放入其他槽位，不能重复放置"
                );
        }
        return false;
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

    // 搅拌阶段才开始判断当前材料组合能否对应任务配方。
    const Recipe candidate = findPartialRecipe();

    if (candidate.id.isEmpty()) {
        if (topInfoLabel) {
            topInfoLabel->setText(
                "当前材料组合无法匹配配方，请检查槽位。"
                );
        }
        return;
    }

    int targetSlot = -1;
    int requiredTimes = 0;

    // 优先处理玩家当前选中的槽位。
    if (selectedSlotIndex >= 0 &&
        selectedSlotIndex < SLOT_COUNT &&
        !slotMaterials[selectedSlotIndex].isEmpty()) {
        for (const StirStep &step : candidate.stirSteps) {
            if (step.afterSlot == selectedSlotIndex &&
                step.times > 0 &&
                stirCounts[selectedSlotIndex] < step.times) {
                targetSlot = selectedSlotIndex;
                requiredTimes = step.times;
                break;
            }
        }
    }

    // 未选中可搅拌槽位时，按配方步骤顺序寻找第一个未完成的步骤。
    if (targetSlot < 0) {
        for (const StirStep &step : candidate.stirSteps) {
            const int slot = step.afterSlot;

            if (slot < 0 || slot >= SLOT_COUNT)
                continue;

            if (slotMaterials[slot].isEmpty())
                continue;

            if (step.times <= 0 || stirCounts[slot] >= step.times)
                continue;

            targetSlot = slot;
            requiredTimes = step.times;
            break;
        }
    }

    if (targetSlot < 0) {
        if (topInfoLabel) {
            topInfoLabel->setText(
                "当前配方无需搅拌或搅拌已完成"
                );
        }
        return;
    }

    ++stirCounts[targetSlot];

    // 统计本锅累计搅拌次数，并在顶部短暂提示。
    int totalStirCount = 0;
    for (int i = 0; i < SLOT_COUNT; ++i)
        totalStirCount += stirCounts[i];

    if (stirHintLabel) {
        const unsigned long long hintGeneration = ++stirHintGeneration;
        stirHintLabel->setText(
            QString("已搅拌 %1 下（当前槽位 %2：%3/%4）")
                .arg(totalStirCount)
                .arg(targetSlot + 1)
                .arg(stirCounts[targetSlot])
                .arg(requiredTimes)
            );
        stirHintLabel->show();

        // 使用代数标记，避免连续点击时旧 singleShot 提前隐藏新提示。
        QTimer::singleShot(1500, this, [this, hintGeneration]() {
            if (hintGeneration == stirHintGeneration && stirHintLabel)
                stirHintLabel->hide();
        });
    }

    if (topInfoLabel) {
        topInfoLabel->setText(
            QString("槽位 %1：已搅拌 %2/%3 次")
                .arg(targetSlot + 1)
                .arg(stirCounts[targetSlot])
                .arg(requiredTimes)
            );
    }
}

// ==================== 8. 开始熬制 ====================

void BrewingPage::startBrewing()
{
    if (statusResetTimer)
        statusResetTimer->stop();

    if (isBrewing)
        return;

    // 开始熬制时隐藏搅拌提示。
    ++stirHintGeneration;
    if (stirHintLabel)
        stirHintLabel->hide();

    // 不在开始时校验材料、剂量或搅拌步骤。
    // 倒计时长度取当前任务第一个有效目标配方的 brewSeconds，
    // 该配方仅用于提供时长，不代表玩家当前配方正确。
    totalBrewSeconds = 0;
    const TaskDef task = GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        const int duration = getBrewDuration(target.first);
        if (duration > 0) {
            totalBrewSeconds = duration;
            break;
        }
    }

    // 任务配置缺失时仍允许进入结算，使用 5 秒兜底，错误配方最终会失败。
    if (totalBrewSeconds <= 0)
        totalBrewSeconds = 5;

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
    bool saveFailed = false;

    // 熬制失败时扣除一颗星，最低为 0 星，并同步到存档。
    if (!success) {
        if (currentTaskStars > 0)
            --currentTaskStars;

        currentTaskStars = qBound(0, currentTaskStars, 3);
        GameData::instance().save().currentTaskStars = currentTaskStars;
        updateStarDisplay();

        // 即使当前已经是 0 星，也保存一次，确保内存与磁盘存档一致。
        if (!GameData::instance().saveToDisk())
            saveFailed = true;
    }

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

            // 断点续做：同步写入存档，并检查保存结果。
            GameData::instance().save().bottleProgress[recipeId] =
                recipeProgress[recipeId];

            if (!GameData::instance().saveToDisk())
                saveFailed = true;
        }

        updateTaskProgressLabel();

        if (isTaskComplete()) {
            if (topInfoLabel) {
                QString message =
                    QString("%1：所有药水目标均已完成！").arg(task.name);

                if (saveFailed)
                    message += "\n存档保存失败！";

                topInfoLabel->setText(message);
            }

            // 任务完成：清空当前任务的进度缓存，并检查保存结果。
            for (const auto &target : task.targets) {
                GameData::instance().save().bottleProgress[target.first] = 0;
            }

            if (!GameData::instance().saveToDisk())
                saveFailed = true;

            // 如果清空进度时保存失败，也保留任务完成提示并追加错误信息。
            if (saveFailed && topInfoLabel) {
                topInfoLabel->setText(
                    QString("%1：所有药水目标均已完成！\n存档保存失败！")
                        .arg(task.name)
                    );
            }

            // 完成任务时清空最后一锅。
            clearSlots();

            setOperationEnabled(false);

            emit taskFinished(currentTaskId, currentTaskStars);
            return;
        }

        const Recipe brewedRecipe =
            GameData::instance().recipeById(recipeId);

        if (topInfoLabel) {
            QString message = QString("成功制作：%1").arg(brewedRecipe.name);

            if (saveFailed)
                message += "\n存档保存失败！";

            topInfoLabel->setText(message);
        }

        // 2 秒后恢复任务进度提示。
        if (statusResetTimer)
            statusResetTimer->start(2000);
    } else {
        if (topInfoLabel) {
            QString message =
                "熬制失败！请检查材料、槽位、剂量和搅拌步骤";

            if (saveFailed)
                message += "\n存档保存失败！";

            topInfoLabel->setText(message);
        }

        // 2 秒后恢复任务进度提示。
        if (statusResetTimer)
            statusResetTimer->start(2000);
    }

    clearSlots();
    setOperationEnabled(true);

    if (brewProgressBar) {
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("%p%");
        brewProgressBar->hide();
    }
}

// ==================== 10. 配方数据查询 ====================

Recipe BrewingPage::findPartialRecipe() const
{
    // 依赖当前 recipes.json 中不同配方的原料 id 不重叠；后续若新增共享原料的配方，需改为唯一匹配，否则搅拌点判定会错配。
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
    // 统计实际放入的原料数量。
    int actualCount = 0;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty()) {
            ++actualCount;
        }
    }

    // 空槽位不对应任何配方。
    if (actualCount == 0) {
        return QString();
    }

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    // 按任务目标中的配方顺序检查。
    // 如果多个配方的完整规则都相同，确定性地返回第一个匹配项。
    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        if (recipe.id.isEmpty()) {
            continue;
        }

        // 原料数量必须完全一致，不能缺料或多料。
        if (actualCount != recipe.ingredients.size()) {
            continue;
        }

        bool matched = true;
        bool expectedSlots[SLOT_COUNT] = {false};

        // 逐条检查配方中的原料规则。
        for (const IngredientRule &rule : recipe.ingredients) {
            // 配方定义的槽位必须有效，且不能重复指定同一槽位。
            if (rule.slotIndex < 0
                || rule.slotIndex >= SLOT_COUNT
                || expectedSlots[rule.slotIndex]) {
                matched = false;
                break;
            }

            expectedSlots[rule.slotIndex] = true;

            const int slot = rule.slotIndex;

            // 指定槽位必须有原料，原料 ID 必须一致。
            if (slotMaterials[slot].isEmpty()
                || slotMaterials[slot] != rule.id) {
                matched = false;
                break;
            }

            // 剂量必须在配方规定范围内。
            if (slotDoses[slot] < rule.minDose
                || slotDoses[slot] > rule.maxDose) {
                matched = false;
                break;
            }
        }

        if (!matched) {
            continue;
        }

        // 配方定义了搅拌步骤时，必须满足所有搅拌要求。
        // 没有定义搅拌步骤的配方不额外要求搅拌。
        for (const StirStep &step : recipe.stirSteps) {
            if (step.afterSlot < 0
                || step.afterSlot >= SLOT_COUNT
                || !expectedSlots[step.afterSlot]
                || step.times < 0
                || stirCounts[step.afterSlot] < step.times) {
                matched = false;
                break;
            }
        }

        if (!matched) {
            continue;
        }

        // 原料数量、槽位、原料 ID、剂量和搅拌条件均匹配。
        return recipe.id;
    }

    // 没有任何配方完全匹配时，不猜测配方。
    return QString();
}


QString BrewingPage::identifyRecipeIdLoose() const
{
    // 空锅不对应任何配方。
    int actualCount = 0;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty())
            ++actualCount;
    }

    if (actualCount == 0)
        return QString();

    const TaskDef task =
        GameData::instance().taskById(currentTaskId);

    // 按任务目标顺序检查，确保多配方命中时结果确定。
    for (const auto &target : task.targets) {
        const Recipe recipe =
            GameData::instance().recipeById(target.first);

        if (recipe.id.isEmpty())
            continue;

        // 实际放入的原料数量必须与配方要求完全一致。
        if (actualCount != recipe.ingredients.size())
            continue;

        bool matched = true;
        bool expectedSlots[SLOT_COUNT] = {false};

        // 检查每条配方规则对应的槽位、原料 ID 和剂量。
        for (const IngredientRule &rule : recipe.ingredients) {
            if (rule.slotIndex < 0 ||
                rule.slotIndex >= SLOT_COUNT ||
                expectedSlots[rule.slotIndex]) {
                matched = false;
                break;
            }

            const int slot = rule.slotIndex;
            expectedSlots[slot] = true;

            if (slotMaterials[slot].isEmpty() ||
                slotMaterials[slot] != rule.id ||
                slotDoses[slot] < rule.minDose ||
                slotDoses[slot] > rule.maxDose) {
                matched = false;
                break;
            }
        }

        if (!matched)
            continue;

        // 所有非空槽位都必须属于当前配方的规则。
        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i].isEmpty())
                continue;

            if (!expectedSlots[i]) {
                matched = false;
                break;
            }
        }

        if (matched)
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
    // 即使搅拌尚未完成，只要材料、槽位和剂量可识别，也尽可能保留配方 ID。
    recipeId = identifyRecipeIdLoose();
    return false;
}

int BrewingPage::getBrewDuration(const QString &recipeId) const
{
    if (recipeId.isEmpty())
        return 0;

    const Recipe recipe =
        GameData::instance().recipeById(recipeId);

    if (recipe.id.isEmpty() || recipe.brewSeconds <= 0)
        return 0;

    // 将配方原定熬制时间缩短为约一半，最短保留 3 秒。
    // 例如：5 秒变为 3 秒，10 秒变为 5 秒，20 秒变为 10 秒。
    return qMax(3, (recipe.brewSeconds + 1) / 2);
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

void BrewingPage::onResetClicked()
{
    if (statusResetTimer)
        statusResetTimer->stop();

    // 酿造过程中不允许通过重置按钮打断状态。
    if (isBrewing) {
        return;
    }

    // 清空所有槽位、剂量和搅拌记录。
    ++stirHintGeneration;
    if (stirHintLabel)
        stirHintLabel->hide();
    clearSlots();

    // 重置酿造进度。
    if (brewProgressBar) {
        brewProgressBar->setValue(0);
    }

    // 恢复顶部任务提示。
    updateTaskProgressLabel();

    // 恢复操作控件的可用状态。
    setOperationEnabled(true);

    // 重置后不默认选中任何槽位。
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

void BrewingPage::updateStarDisplay()
{
    if (!starLabel)
        return;

    currentTaskStars = qBound(0, currentTaskStars, 3);
    starLabel->setText(QString(currentTaskStars, QChar(0x2605)));

    starLabel->setStyleSheet(
        "QLabel { background-color: transparent; "
        "color: #C58B18; border: none; }"
        );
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

    if (resetBtn)
        resetBtn->setEnabled(enabled);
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