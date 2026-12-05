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
#include <QPixmap>
#include <QIcon>
#include <QFile>
#include <QTimer>

// ==================== 1. 构造函数 ====================

BrewingPage::BrewingPage(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("魔药熬制");

    // 设置整体透明，让底层的背景图透出来
    setStyleSheet(
        "QWidget { background-color: transparent; "
        "color: #5C3317; font-family: 'Microsoft YaHei'; }"
        );

    // ---------------------------------------------------------
    // 操作台背景图 (QLabel 方式)
    // ---------------------------------------------------------
    bgLabel = new QLabel(this);
    bgLabel->setGeometry(0, 0, 1280, 720);

    QPixmap bgPix(":/assets/images/backgrounds/bg_brewing_main.png");
    if (!bgPix.isNull()) {
        bgPix = bgPix.scaled(1280, 720, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        int x = (bgPix.width() - 1280) / 2;
        int y = (bgPix.height() - 720) / 2;
        bgPix = bgPix.copy(x, y, 1280, 720);
        bgLabel->setPixmap(bgPix);
    } else {
        bgLabel->setStyleSheet("background-color: #F5EBD2;");
        qDebug() << "警告：操作台背景图加载失败，请检查路径！";
    }
    bgLabel->lower(); // 置于底层，防止遮挡其他控件
    // ---------------------------------------------------------

    // 1. 顶部任务信息（恢复显示文字）
    topInfoLabel = new QLabel(this);
    topInfoLabel->setGeometry(250, 15, 780, 45);
    topInfoLabel->setAlignment(Qt::AlignCenter);
    topInfoLabel->setFont(QFont("Microsoft YaHei", 16, QFont::Bold));
    topInfoLabel->setStyleSheet(
        "QLabel { background-color: transparent; color: #4A2E15; border: none; }"
        );

    // 药水成品/失败展示图（留空位）
    resultImageLabel = new QLabel(this);
    resultImageLabel->setGeometry(490, 260, 300, 300);
    resultImageLabel->setAlignment(Qt::AlignCenter);
    resultImageLabel->hide();

    // ==================== 2. 右上角导航（完全透明，无字无边框） ====================
    const QString navNames[3] = {"菜单", "任务", "对话"};

    for (int i = 0; i < 3; ++i) {
        navBtns[i] = new QPushButton(navNames[i], this);
        navBtns[i]->setGeometry(1160, 20 + i * 63 + (i == 2 ? 10 : 0), 100, 40);
        navBtns[i]->setStyleSheet(
            "QPushButton { background-color: transparent; color: transparent; border: none; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 80); border-radius: 8px; }"
            "QPushButton:pressed { background-color: rgba(139, 69, 19, 150); border-radius: 8px; }"
            );
    }

    connect(navBtns[0], &QPushButton::clicked, this, &BrewingPage::navMenuClicked);
    connect(navBtns[1], &QPushButton::clicked, this, &BrewingPage::navTaskClicked);
    connect(navBtns[2], &QPushButton::clicked, this, &BrewingPage::navDialogClicked);

    // 原料 ID 与界面名称映射
    materialIds = {
        "firefly_powder", "snake_fang", "porcupine_quill", "nettle", "worm", "daffodil_root", "wormwood"
    };

    materialNames = {
        "萤火虫粉", "蛇牙", "豪猪刺", "荨麻", "蠕虫", "水仙根粉", "艾草"
    };

    {
        const auto recipes = GameData::instance().recipes();
        for (const Recipe &recipe : recipes) {
            for (const IngredientRule &rule : recipe.ingredients) {
                if (!materialIds.contains(rule.id)) {
                    qWarning().noquote() << QString("配方原料配置错误：配方 ID=%1，配方名称=%2，缺失原料 ID=%3")
                                                .arg(recipe.id).arg(recipe.name).arg(rule.id);
                }
            }
        }
    }

    const int matCount = materialNames.size();
    const int matW = 110;
    const int matH = 120;
    const int matGap = 20;
    const int totalMatWidth = matCount * matW + (matCount - 1) * matGap;
    const int matStartX = (1280 - totalMatWidth) / 2 - 30;

    // 原料按钮（去掉边框和文字）
    for (int i = 0; i < matCount; ++i) {
        QPushButton *btn = new QPushButton(materialNames[i], this);
        btn->setGeometry(matStartX + i * (matW + matGap), 70, matW, matH);
        btn->setStyleSheet(
            "QPushButton { background-color: transparent; color: transparent; border: none; border-radius: 10px; }"
            "QPushButton:hover { background-color: rgba(210, 180, 140, 100); }"
            "QPushButton:pressed { background-color: rgba(139, 69, 19, 150); }"
            );
        materialBtns.append(btn);
        const QString materialId = materialIds[i];
        connect(btn, &QPushButton::clicked, this, [this, materialId]() {
            onMaterialClicked(materialId);
        });
    }

    // 四个操作槽
    const int slotW = 100;
    const int slotH = 100;
    const int slotGap = 50;
    const int totalSlotWidth = SLOT_COUNT * slotW + (SLOT_COUNT - 1) * slotGap;
    const int slotStartX = (1280 - totalSlotWidth) / 2 + 32;
    const int slotY = 230;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        slotBtns[i] = new QPushButton(this);
        const int slotX = slotStartX + i * (slotW + slotGap)
                          - (i == 0 ? 4 : 0)
                          - (i > 0 ? 20 : 0)
                          - (i >= 2 ? (i - 1) * 9 : 0);
        const int doseControlY = slotY + slotH + 11;
        slotBtns[i]->setGeometry(slotX, slotY, slotW, slotH);
        slotBtns[i]->setFont(QFont("Microsoft YaHei", 12, QFont::Bold));

        connect(slotBtns[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onSlotClicked();
        });

        slotBtns[i]->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(slotBtns[i], &QWidget::customContextMenuRequested, this, [this, i](const QPoint &pos) {
            if (isBrewing) return;
            if (slotMaterials[i].isEmpty()) {
                return;
            }
            QMenu menu(this);
            QAction *clearAction = menu.addAction(QStringLiteral("清空该槽位"));
            QAction *chosen = menu.exec(slotBtns[i]->mapToGlobal(pos));
            if (chosen != clearAction) return;
            for (int j = i; j < SLOT_COUNT; ++j) {
                slotMaterials[j].clear();
                slotDoses[j] = 0;
                stirCounts[j] = 0;
                updateSlotDisplay(j);
            }
            resetStirProgressFrom(i);
            selectedSlotIndex = firstEmptySlot();
            if (selectedSlotIndex >= SLOT_COUNT) selectedSlotIndex = -1;
            updateSlotHighlight();
        });

        // 【人工5】减号按钮改用 controls 目录图片
        minusBtn[i] = new QPushButton(this);
        minusBtn[i]->setGeometry(slotX + 2, doseControlY, 30, 32);
        minusBtn[i]->setIcon(QIcon(":/assets/images/controls/button_minus.png"));
        minusBtn[i]->setIconSize(QSize(26, 26));
        minusBtn[i]->setCursor(Qt::PointingHandCursor);
        connect(minusBtn[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onDoseMinusClicked();
        });

        // 4. 数字显示（加上明显的白底、边框和加粗字体）
        doseLabel[i] = new QLabel("0", this);
        doseLabel[i]->setGeometry(slotX + 34, doseControlY, 32, 32);
        doseLabel[i]->setAlignment(Qt::AlignCenter);
        doseLabel[i]->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));
        doseLabel[i]->setStyleSheet(
            "QLabel { background-color: rgba(255, 255, 255, 180); color: #4A2E15; border: 1px solid #8B4513; border-radius: 6px; }"
            );

        // 【人工5】加号按钮改用 controls 目录图片
        plusBtn[i] = new QPushButton(this);
        plusBtn[i]->setGeometry(slotX + 68, doseControlY, 30, 32);
        plusBtn[i]->setIcon(QIcon(":/assets/images/controls/button_plus.png"));
        plusBtn[i]->setIconSize(QSize(26, 26));
        plusBtn[i]->setCursor(Qt::PointingHandCursor);
        connect(plusBtn[i], &QPushButton::clicked, this, [this, i]() {
            selectedSlotIndex = i;
            onDosePlusClicked();
        });

        slotMaterials[i].clear();
        slotDoses[i] = 0;
        stirCounts[i] = 0;
        updateSlotDisplay(i);
    }

    // 4. 加减号按钮（图片按钮，去掉白底边框，只留图片和悬停高亮）
    for (int i = 0; i < SLOT_COUNT; ++i) {
        minusBtn[i]->setStyleSheet(
            "QPushButton { background-color: transparent; border: none; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 60); border-radius: 15px; }"
            "QPushButton:pressed { background-color: rgba(139, 69, 19, 110); border-radius: 15px; }"
            );
        plusBtn[i]->setStyleSheet(
            "QPushButton { background-color: transparent; border: none; }"
            "QPushButton:hover { background-color: rgba(139, 69, 19, 60); border-radius: 15px; }"
            "QPushButton:pressed { background-color: rgba(139, 69, 19, 110); border-radius: 15px; }"
            );
    }

    // 搅拌按钮（去掉边框和文字）
    stirBtn = new QPushButton("搅拌", this);
    stirBtn->setGeometry(345, 490, 110, 110);
    stirBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
    stirBtn->setStyleSheet(
        "QPushButton { background-color: transparent; color: transparent; border: none; border-radius: 55px; }"
        "QPushButton:hover { background-color: rgba(139, 69, 19, 100); }"
        "QPushButton:pressed { background-color: rgba(139, 69, 19, 150); }"
        );
    connect(stirBtn, &QPushButton::clicked, this, &BrewingPage::onStirClicked);

    // 开始熬制按钮（去掉边框和文字）
    startBrewBtn = new QPushButton("开始\n熬制", this);
    startBrewBtn->setGeometry(192, 468, 132, 132);
    startBrewBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
    startBrewBtn->setStyleSheet(
        "QPushButton { background-color: transparent; color: transparent; border: none; border-radius: 66px; }"
        "QPushButton:hover { background-color: rgba(139, 69, 19, 100); }"
        "QPushButton:pressed { background-color: rgba(139, 69, 19, 150); }"
        );
    connect(startBrewBtn, &QPushButton::clicked, this, &BrewingPage::startBrewing);

    // ==================== 3. 重置按钮（改用 controls 目录图片） ====================
    resetBtn = new QPushButton(this);
    resetBtn->setGeometry(880, 515, 70, 70);
    resetBtn->setIcon(QIcon(":/assets/images/controls/button_reset.png"));
    resetBtn->setIconSize(QSize(66, 66));
    resetBtn->setCursor(Qt::PointingHandCursor);
    resetBtn->setStyleSheet(
        "QPushButton { background-color: transparent; border: none; }"
        "QPushButton:hover { background-color: rgba(139, 69, 19, 50); border-radius: 35px; }"
        "QPushButton:pressed { background-color: rgba(139, 69, 19, 100); border-radius: 35px; }"
        );
    connect(resetBtn, &QPushButton::clicked, this, &BrewingPage::onResetClicked);

    // 进度条
    brewProgressBar = new QProgressBar(this);
    brewProgressBar->setGeometry(419, 653, 442, 30);
    brewProgressBar->setRange(0, 100);
    brewProgressBar->setValue(0);
    brewProgressBar->setTextVisible(true);
    brewProgressBar->setFormat("%p%");
    brewProgressBar->setStyleSheet(
        "QProgressBar { background-color: rgba(245, 235, 210, 150); color: #4A2E15; "
        "border: 2px solid #8B4513; border-radius: 15px; text-align: center; font-weight: bold; }"
        "QProgressBar::chunk { background-color: rgba(139, 69, 19, 180); border-radius: 12px; }"
        );
    brewProgressBar->hide();

    // 倒计时
    brewTimer = new QTimer(this);
    brewTimer->setInterval(1000);
    connect(brewTimer, &QTimer::timeout, this, &BrewingPage::onBrewTimerTimeout);

    statusResetTimer = new QTimer(this);
    statusResetTimer->setSingleShot(true);
    connect(statusResetTimer, &QTimer::timeout, this, &BrewingPage::updateTaskProgressLabel);

    // 结算结果展示 2 秒后再推进剧情；这个计时器必须在切页/新游戏时能取消。
    resultTimer = new QTimer(this);
    resultTimer->setSingleShot(true);
    connect(resultTimer, &QTimer::timeout, this, &BrewingPage::onResultTimeout);

    // 恢复「任务已达标但要等 MainWindow 推进」的存档时补发 taskFinished。
    // 用成员计时器而不是 QTimer::singleShot，hideEvent 里才能取消。
    autoAdvanceTimer = new QTimer(this);
    autoAdvanceTimer->setSingleShot(true);
    connect(autoAdvanceTimer, &QTimer::timeout, this, [this]() {
        emit taskFinished(currentTaskId);
    });

    setupTask(0);
}

// ==================== 2. 设置任务 ====================

void BrewingPage::setupTask(int taskId)
{
    cancelPendingResult();
    if (statusResetTimer) statusResetTimer->stop();
    if (resultImageLabel) resultImageLabel->hide();

    if (brewTimer) brewTimer->stop();

    isBrewing = false;
    isPaused = false;
    currentTaskId = taskId;
    remainingSeconds = 0;
    totalBrewSeconds = 0;
    selectedSlotIndex = -1;
    recipeProgress.clear();

    const TaskDef task = GameData::instance().taskById(currentTaskId);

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

    if (isTaskComplete()) {
        if (topInfoLabel) topInfoLabel->setText(QString("%1：所有药水目标均已完成！").arg(task.name));
        // 不要把 bottleProgress 清零：真正的任务推进在 MainWindow 收到
        // taskFinished 之后。否则成品图展示的 2 秒内退出，会留下
        // 「旧任务 + 0 瓶」的存档，继续游戏就得整项重做。
        clearSlots();
        setOperationEnabled(false);
        // 等待自动推进的这一小段时间里也不要允许切页：
        // 一旦切走，hideEvent 会取消补发，任务得等下次进来才推进。
        setNavigationEnabled(false);
        if (autoAdvanceTimer) {
            autoAdvanceTimer->start(0);
        }
        return;
    }
    updateSlotHighlight();
}

// ==================== 3. 切页暂停与恢复 ====================

void BrewingPage::pauseBrewing()
{
    if (!isBrewing) return;
    if (brewTimer) brewTimer->stop();
    isPaused = true;
    if (topInfoLabel) topInfoLabel->setText(QString("熬制已暂停，剩余 %1 秒").arg(remainingSeconds));
}

void BrewingPage::hideEvent(QHideEvent *event)
{
    pauseBrewing();
    // 离开操作台时，尚未触发的成功/失败/通关回调一律作废，
    // 否则玩家已经回到标题或开了新游戏，两秒后还会被旧剧情拽走。
    cancelPendingResult();
    QWidget::hideEvent(event);
}

void BrewingPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (isBrewing && isPaused && remainingSeconds > 0) {
        isPaused = false;
        if (brewTimer) brewTimer->start(1000);
        if (topInfoLabel) topInfoLabel->setText(QString("正在熬制……剩余 %1 秒").arg(remainingSeconds));
    }
}

// ==================== 4. 点击槽位 ====================

void BrewingPage::onSlotClicked()
{
    if (isBrewing) return;
    if (selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT) return;
    updateSlotHighlight();
    if (topInfoLabel) topInfoLabel->setText(QString("已选槽位 %1").arg(selectedSlotIndex + 1));
}

// ==================== 5. 添加原料 ====================

void BrewingPage::onMaterialClicked(const QString &materialId)
{
    if (statusResetTimer) statusResetTimer->stop();
    if (isBrewing || materialId.isEmpty()) return;

    int index = selectedSlotIndex;
    // 选中的槽位如果已经放了原料，就自动落到下一个空槽。
    // 这样放完槽位 1 后，即使焦点/选中状态还停在槽位 1，也不用先点槽位 2 才能继续投料。
    if (index < 0 || index >= SLOT_COUNT || !slotMaterials[index].isEmpty()) {
        index = firstEmptySlot();
    }

    if (index < 0 || index >= SLOT_COUNT) {
        return;
    }

    if (!canPlaceNextIngredient(index, materialId)) return;

    slotMaterials[index] = materialId;
    slotDoses[index] = 1;
    stirCounts[index] = 0;

    updateSlotDisplay(index);
    updateDoseColor(index);

    selectedSlotIndex = firstEmptySlot();
    if (selectedSlotIndex >= SLOT_COUNT) selectedSlotIndex = -1;
    updateSlotHighlight();

    if (topInfoLabel) {
        topInfoLabel->setText(QString("已将‘%1’放入槽位 %2").arg(materialDisplayName(materialId)).arg(index + 1));
    }
}

bool BrewingPage::isMaterialAlreadyPlaced(const QString &materialId, int excludeSlotIndex) const
{
    if (materialId.isEmpty()) return false;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (i == excludeSlotIndex) continue;
        if (slotMaterials[i] == materialId) return true;
    }
    return false;
}

bool BrewingPage::canPlaceNextIngredient(int slotIndex, const QString &materialId)
{
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT) return false;

    if (!slotMaterials[slotIndex].isEmpty()) {
        return false;
    }

    if (isMaterialAlreadyPlaced(materialId, slotIndex)) {
        return false;
    }

    return true;
}

// ==================== 6. 剂量调整 ====================

void BrewingPage::onDoseMinusClicked()
{
    if (isBrewing || selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT) return;
    const int index = selectedSlotIndex;
    if (slotMaterials[index].isEmpty() || slotDoses[index] <= 1) return;

    --slotDoses[index];
    clearSlotsAfter(index);
    resetStirProgressFrom(index);
    updateSlotDisplay(index);
    updateDoseColor(index);
    updateTaskProgressLabel();
}

void BrewingPage::onDosePlusClicked()
{
    if (isBrewing || selectedSlotIndex < 0 || selectedSlotIndex >= SLOT_COUNT) return;
    const int index = selectedSlotIndex;
    if (slotMaterials[index].isEmpty() || slotDoses[index] >= 10) return;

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
    if (isBrewing) return;

    // 槽位里一个原料都没有时，先提示放料，不要静默无反应
    bool anyMaterial = false;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty()) { anyMaterial = true; break; }
    }
    if (!anyMaterial) {
        if (topInfoLabel) topInfoLabel->setText("请先放入原料再搅拌");
        if (statusResetTimer) statusResetTimer->start(1800);
        return;
    }

    const Recipe candidate = findPartialRecipe();
    if (candidate.id.isEmpty()) {
        if (topInfoLabel) topInfoLabel->setText("还没凑齐配方原料，先按配方放材料");
        if (statusResetTimer) statusResetTimer->start(1800);
        return;
    }

    // 教程里的平静药剂这类配方本身不需要搅拌，点了要给出说明
    if (candidate.stirSteps.isEmpty()) {
        if (topInfoLabel) topInfoLabel->setText("这个配方不需要搅拌，直接点「熬制」就好");
        if (statusResetTimer) statusResetTimer->start(2000);
        return;
    }

    int targetSlot = -1;
    int requiredTimes = 0;

    if (selectedSlotIndex >= 0 && selectedSlotIndex < SLOT_COUNT && !slotMaterials[selectedSlotIndex].isEmpty()) {
        for (const StirStep &step : candidate.stirSteps) {
            if (step.afterSlot == selectedSlotIndex && step.times > 0 && stirCounts[selectedSlotIndex] < step.times) {
                targetSlot = selectedSlotIndex;
                requiredTimes = step.times;
                break;
            }
        }
    }

    if (targetSlot < 0) {
        for (const StirStep &step : candidate.stirSteps) {
            const int slot = step.afterSlot;
            if (slot < 0 || slot >= SLOT_COUNT || slotMaterials[slot].isEmpty()) continue;
            if (step.times <= 0 || stirCounts[slot] >= step.times) continue;
            targetSlot = slot;
            requiredTimes = step.times;
            break;
        }
    }

    if (targetSlot < 0) {
        if (topInfoLabel) topInfoLabel->setText("这个配方的搅拌次数已经够了");
        if (statusResetTimer) statusResetTimer->start(1500);
        return;
    }

    ++stirCounts[targetSlot];
    int totalStirCount = 0;
    for (int i = 0; i < SLOT_COUNT; ++i) totalStirCount += stirCounts[i];

    // 【人工1】搅拌提示并入顶部那行"任务进度"，不再单独出现在第二行
    if (topInfoLabel) {
        topInfoLabel->setText(QString("搅拌中：槽位 %1 已搅拌 %2/%3 下（累计 %4 下）")
                                  .arg(targetSlot + 1).arg(stirCounts[targetSlot]).arg(requiredTimes).arg(totalStirCount));
    }
    // 1.5 秒后自动恢复成任务进度文字
    if (statusResetTimer) statusResetTimer->start(1500);

    // 【人工2】搅拌完立即把选中槽位挪到下一个空槽，之后点原材料可直接放入
    selectedSlotIndex = firstEmptySlot();
    if (selectedSlotIndex >= SLOT_COUNT) selectedSlotIndex = -1;
    updateSlotHighlight();
}

// ==================== 8. 开始熬制 ====================

void BrewingPage::startBrewing()
{
    if (statusResetTimer) statusResetTimer->stop();
    if (isBrewing) return;

    // 空槽不允许直接开熬，否则要等倒计时结束才知道白熬一锅
    {
        bool anyMaterial = false;
        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (!slotMaterials[i].isEmpty()) { anyMaterial = true; break; }
        }
        if (!anyMaterial) {
            if (topInfoLabel) topInfoLabel->setText("请先放入原料再开始熬制");
            if (statusResetTimer) statusResetTimer->start(2000);
            return;
        }
    }

    // 已经做够数量的配方不再启动熬制，否则会显示「成功制作」但进度不增加。
    {
        const QString looseRecipeId = identifyRecipeIdLoose();
        if (!looseRecipeId.isEmpty()) {
            const TaskDef task = GameData::instance().taskById(currentTaskId);
            for (const auto &target : task.targets) {
                if (target.first == looseRecipeId
                    && recipeProgress.value(target.first, 0) >= target.second) {
                    if (topInfoLabel) {
                        topInfoLabel->setText("该药水数量已完成，请制作其他药水");
                    }
                    if (statusResetTimer) statusResetTimer->start(2000);
                    return;
                }
            }
        }
    }

    // 根据玩家当前放入的原料组合识别实际正在制作的配方。
    const Recipe currentRecipe = findPartialRecipe();

    if (!currentRecipe.id.isEmpty()) {
        totalBrewSeconds = getBrewDuration(currentRecipe.id);
    } else {
        // 当前材料无法匹配任何任务配方时，使用 3 秒兜底时间。
        totalBrewSeconds = 3;
    }

    if (totalBrewSeconds <= 0)
        totalBrewSeconds = 3;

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

    if (topInfoLabel) topInfoLabel->setText(QString("正在熬制……剩余 %1 秒").arg(remainingSeconds));
    if (brewTimer) brewTimer->start(1000);
}

// ==================== 9. 倒计时及结算 ====================

void BrewingPage::onBrewTimerTimeout()
{
    if (!isBrewing) {
        if (brewTimer) brewTimer->stop();
        return;
    }

    --remainingSeconds;
    if (remainingSeconds < 0) remainingSeconds = 0;

    if (brewProgressBar && totalBrewSeconds > 0) {
        const int elapsed = totalBrewSeconds - remainingSeconds;
        const int progress = elapsed * 100 / totalBrewSeconds;
        brewProgressBar->setValue(progress);
    }

    if (topInfoLabel) topInfoLabel->setText(QString("正在熬制……剩余 %1 秒").arg(remainingSeconds));
    if (remainingSeconds > 0) return;

    if (brewTimer) brewTimer->stop();
    isBrewing = false;
    isPaused = false;

    QString recipeId;
    const bool success = checkRecipe(recipeId);
    bool saveFailed = false;

    if (brewProgressBar) {
        brewProgressBar->setValue(100);
        brewProgressBar->setFormat("熬制完成：%p%");
    }

    if (success) {
        // 【人工3】恢复药水成品图展示，并置于最上层避免被其它控件遮挡
        QString potionImg = QString(":/assets/images/potions/potion_%1.png").arg(recipeId);

        // 配方 id 和文件名不完全一致时做一次兼容：
        // 例如 forgetfulness_potion 对应的是 potion_forgetfulness.png
        if (!QFile::exists(potionImg)) {
            QString shortId = recipeId;
            if (shortId.endsWith("_potion")) {
                shortId.chop(QStringLiteral("_potion").size());
            }
            const QString altImg =
                QString(":/assets/images/potions/potion_%1.png").arg(shortId);
            if (QFile::exists(altImg)) {
                potionImg = altImg;
            }
        }

        QPixmap pix(potionImg);
        if (!pix.isNull() && resultImageLabel) {
            resultImageLabel->setPixmap(pix.scaled(300, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            resultImageLabel->show();
            resultImageLabel->raise();
        }

        emit potionBrewed(recipeId, true);
    } else {
        // 【人工3】失败时展示失败图
        QPixmap failPix(":/assets/images/potions/potion_failed.png");
        if (!failPix.isNull() && resultImageLabel) {
            resultImageLabel->setPixmap(failPix.scaled(300, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            resultImageLabel->show();
            resultImageLabel->raise();
        }
    }

    if (success) {
        const TaskDef task = GameData::instance().taskById(currentTaskId);
        bool targetFound = false;
        int requiredCount = 0;

        for (const auto &target : task.targets) {
            if (target.first == recipeId) {
                targetFound = true;
                requiredCount = target.second;
                break;
            }
        }

        if (targetFound && recipeProgress.value(recipeId, 0) < requiredCount) {
            recipeProgress[recipeId] = recipeProgress.value(recipeId, 0) + 1;
            GameData::instance().save().bottleProgress[recipeId] = recipeProgress[recipeId];
            if (!GameData::instance().saveToDisk()) saveFailed = true;
        }

        updateTaskProgressLabel();

        if (isTaskComplete()) {
            if (topInfoLabel) {
                QString message = QString("%1：所有药水目标均已完成！").arg(task.name);
                if (saveFailed) message += "\n存档保存失败！";
                topInfoLabel->setText(message);
            }

            // 瓶数保留到 MainWindow 推进 currentTask 后再清，
            // 这样 2 秒展示期间退出也不会出现「任务未推进但进度已清零」。
            clearSlots();
            setOperationEnabled(false);
            // 最后一瓶的成品图也先停 2 秒，再切到剧情页；离开操作台会取消
            scheduleResult(PendingResult::TaskComplete, recipeId, currentTaskId);
            return;
        }

        const Recipe brewedRecipe = GameData::instance().recipeById(recipeId);
        if (topInfoLabel) {
            QString message = QString("成功制作：%1").arg(brewedRecipe.name);
            if (saveFailed) message += "\n存档保存失败！";
            topInfoLabel->setText(message);
        }
        if (statusResetTimer) statusResetTimer->start(2000);
    } else {
        if (topInfoLabel) {
            QString message = "熬制失败！请检查材料、槽位、剂量和搅拌步骤";
            if (saveFailed) message += "\n存档保存失败！";
            topInfoLabel->setText(message);
        }
        if (statusResetTimer) statusResetTimer->start(2000);
    }

    clearSlots();

    // 结果图要停留 2 秒，这段时间保持操作锁定：
    // 成品图正好压在槽位 2、3 和剂量按钮上，提前开放会点到图后面的控件。
    setOperationEnabled(false);
    if (success) {
        scheduleResult(PendingResult::ContinueAfterSuccess, recipeId, currentTaskId);
    } else {
        scheduleResult(PendingResult::FailedStory, recipeId, currentTaskId);
    }

    if (brewProgressBar) {
        brewProgressBar->setValue(0);
        brewProgressBar->setFormat("%p%");
        brewProgressBar->hide();
    }
}

// ==================== 9.1 结算结果的延迟推进 ====================

void BrewingPage::scheduleResult(PendingResult kind,
                                 const QString &recipeId,
                                 int taskId)
{
    pendingResult = kind;
    pendingRecipeId = recipeId;
    pendingTaskId = taskId;

    // 结果展示的 2 秒内明确不允许打开菜单/任务/聊天，
    // 否则玩家可能一边看着结算图一边离开，旧回调再把人拽进剧情。
    setNavigationEnabled(false);

    if (!resultTimer) {
        onResultTimeout();
        return;
    }

    // 2 秒展示时间；重复进入结算时重新计时，不会叠出多个回调。
    resultTimer->start(2000);
}

void BrewingPage::cancelPendingResult()
{
    if (resultTimer) {
        resultTimer->stop();
    }
    // setupTask 恢复已完成任务时排队的补发也要一起取消，
    // 否则玩家切页或开新游戏后，旧 taskFinished 还会推进任务号。
    if (autoAdvanceTimer) {
        autoAdvanceTimer->stop();
    }
    pendingResult = PendingResult::None;
    pendingRecipeId.clear();
    pendingTaskId = 0;

    // 取消挂起结果时恢复导航，页面还可能停留在操作台
    setNavigationEnabled(true);
}

void BrewingPage::onResultTimeout()
{
    const PendingResult kind = pendingResult;
    const QString recipeId = pendingRecipeId;
    const int taskId = pendingTaskId;

    pendingResult = PendingResult::None;
    pendingRecipeId.clear();
    pendingTaskId = 0;

    if (kind == PendingResult::None) {
        return;
    }

    if (resultImageLabel) {
        resultImageLabel->hide();
    }

    setNavigationEnabled(true);

    switch (kind) {
    case PendingResult::FailedStory:
        // 失败图看够了，再切到海格/分院帽的对白
        emit potionBrewed(recipeId, false);
        setOperationEnabled(true);
        break;
    case PendingResult::ContinueAfterSuccess:
        setOperationEnabled(true);
        break;
    case PendingResult::TaskComplete:
        // 最后一瓶：保持锁定，直接进入结算剧情
        emit taskFinished(taskId);
        break;
    case PendingResult::None:
        break;
    }
}

// ==================== 10. 配方数据查询 ====================

Recipe BrewingPage::findPartialRecipe() const
{
    const TaskDef task = GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        // 已经达到目标数量的配方不再作为候选，避免重复制作时仍被判定成功。
        if (recipeProgress.value(target.first, 0) >= target.second) continue;

        const Recipe recipe = GameData::instance().recipeById(target.first);
        if (recipe.id.isEmpty()) continue;

        bool matches = true;
        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i].isEmpty()) continue;
            bool foundRule = false;
            for (const IngredientRule &rule : recipe.ingredients) {
                if (rule.slotIndex == i && rule.id == slotMaterials[i]) {
                    foundRule = true;
                    break;
                }
            }
            if (!foundRule) {
                matches = false;
                break;
            }
        }
        if (matches) return recipe;
    }
    return Recipe{};
}

QString BrewingPage::identifyRecipeIdLoose() const
{
    int actualCount = 0;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty()) ++actualCount;
    }
    if (actualCount == 0) return QString();

    const TaskDef task = GameData::instance().taskById(currentTaskId);
    for (const auto &target : task.targets) {
        const Recipe recipe = GameData::instance().recipeById(target.first);
        if (recipe.id.isEmpty() || actualCount != recipe.ingredients.size()) continue;

        bool matched = true;
        bool expectedSlots[SLOT_COUNT] = {false};

        for (const IngredientRule &rule : recipe.ingredients) {
            if (rule.slotIndex < 0 || rule.slotIndex >= SLOT_COUNT || expectedSlots[rule.slotIndex]) {
                matched = false; break;
            }
            const int slot = rule.slotIndex;
            expectedSlots[slot] = true;
            if (slotMaterials[slot].isEmpty() || slotMaterials[slot] != rule.id ||
                slotDoses[slot] < rule.minDose || slotDoses[slot] > rule.maxDose) {
                matched = false; break;
            }
        }
        if (!matched) continue;

        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i].isEmpty()) continue;
            if (!expectedSlots[i]) {
                matched = false; break;
            }
        }
        if (matched) return recipe.id;
    }
    return QString();
}

bool BrewingPage::checkRecipe(QString &recipeId) const
{
    recipeId.clear();
    const TaskDef task = GameData::instance().taskById(currentTaskId);
    int activeSlots = 0;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotMaterials[i].isEmpty()) ++activeSlots;
    }

    for (const auto &target : task.targets) {
        // 已经完成目标数量的配方直接跳过，防止「成功制作」但进度不动。
        if (recipeProgress.value(target.first, 0) >= target.second) continue;

        const Recipe recipe = GameData::instance().recipeById(target.first);
        if (recipe.id.isEmpty() || activeSlots != recipe.ingredients.size()) continue;

        bool ingredientsMatch = true;
        for (const IngredientRule &rule : recipe.ingredients) {
            if (rule.slotIndex < 0 || rule.slotIndex >= SLOT_COUNT) {
                ingredientsMatch = false; break;
            }
            const int slot = rule.slotIndex;
            if (slotMaterials[slot] != rule.id || slotDoses[slot] < rule.minDose || slotDoses[slot] > rule.maxDose) {
                ingredientsMatch = false; break;
            }
        }
        if (!ingredientsMatch) continue;

        for (int i = 0; i < SLOT_COUNT; ++i) {
            if (slotMaterials[i].isEmpty()) continue;
            bool slotBelongsToRecipe = false;
            for (const IngredientRule &rule : recipe.ingredients) {
                if (rule.slotIndex == i && rule.id == slotMaterials[i]) {
                    slotBelongsToRecipe = true; break;
                }
            }
            if (!slotBelongsToRecipe) {
                ingredientsMatch = false; break;
            }
        }
        if (!ingredientsMatch) continue;

        // 【修复 P2-7】：非法搅拌数据直接判错，防止绕过
        bool stirringMatches = true;
        for (const StirStep &step : recipe.stirSteps) {
            if (step.afterSlot < 0 || step.afterSlot >= SLOT_COUNT) {
                stirringMatches = false;
                break;
            }
            if (stirCounts[step.afterSlot] < step.times) {
                stirringMatches = false; break;
            }
        }
        if (!stirringMatches) continue;

        recipeId = recipe.id;
        return true;
    }

    recipeId = identifyRecipeIdLoose();
    return false;
}

int BrewingPage::getBrewDuration(const QString &recipeId) const
{
    if (recipeId.isEmpty()) return 0;
    const Recipe recipe = GameData::instance().recipeById(recipeId);
    if (recipe.id.isEmpty() || recipe.brewSeconds <= 0) return 0;
    return qMax(3, (recipe.brewSeconds + 1) / 2);
}

// ==================== 11. 剂量颜色 ====================

void BrewingPage::updateDoseColor(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT || doseLabel[slotIndex] == nullptr) return;

    // 确保这里的样式和构造函数里保持一致的明显白底
    const QString normalStyle = "QLabel { background-color: rgba(255, 255, 255, 180); color: #4A2E15; border: 1px solid #8B4513; border-radius: 6px; font-weight: bold; }";
    const QString invalidStyle = "QLabel { background-color: rgba(255, 230, 230, 200); color: red; border: 1px solid red; border-radius: 6px; font-weight: bold; }";

    if (slotMaterials[slotIndex].isEmpty()) {
        doseLabel[slotIndex]->setStyleSheet(normalStyle);
        return;
    }

    bool hasRule = false;
    bool doseValid = false;
    const TaskDef task = GameData::instance().taskById(currentTaskId);

    for (const auto &target : task.targets) {
        const Recipe recipe = GameData::instance().recipeById(target.first);
        for (const IngredientRule &rule : recipe.ingredients) {
            if (rule.slotIndex != slotIndex || rule.id != slotMaterials[slotIndex]) continue;
            hasRule = true;
            if (slotDoses[slotIndex] >= rule.minDose && slotDoses[slotIndex] <= rule.maxDose) {
                doseValid = true;
            }
        }
    }
    doseLabel[slotIndex]->setStyleSheet(hasRule && doseValid ? normalStyle : invalidStyle);
}

// ==================== 12. 槽位显示与状态 ====================

void BrewingPage::updateSlotDisplay(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= SLOT_COUNT) return;
    if (!slotBtns[slotIndex] || !doseLabel[slotIndex]) return;

    // 无论是否为空，都清空文字
    slotBtns[slotIndex]->setText("");

    if (slotMaterials[slotIndex].isEmpty()) {
        slotDoses[slotIndex] = 0;
        slotBtns[slotIndex]->setIcon(QIcon()); // 清空图标
        doseLabel[slotIndex]->setText("0");
    } else {
        QString imageId = slotMaterials[slotIndex];
        // 兼容图片资源名与配方 ID 不一致的问题
        if (imageId == "wormwood") {
            imageId = "mugwort";
        } else if (imageId == "porcupine_quill") {
            imageId = "porcupine_quills";
        } else if (imageId == "daffodil_root") {
            imageId = "daffodil_root_powder";
        }

        const QString imagePath = QString(":/assets/images/ingredients/ingredient_%1.png").arg(imageId);

        slotBtns[slotIndex]->setIcon(QIcon(imagePath));
        slotBtns[slotIndex]->setIconSize(QSize(70, 70)); // 图标大小

        doseLabel[slotIndex]->setText(QString::number(slotDoses[slotIndex]));

        if (slotBtns[slotIndex]->icon().isNull()) {
            qWarning() << "原料图标加载失败：" << imagePath;
        }
    }
    updateDoseColor(slotIndex);
}

// 槽位高亮 (去除所有边框和文字排版)
void BrewingPage::updateSlotHighlight()
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (!slotBtns[i]) continue;

        if (i == selectedSlotIndex) {
            slotBtns[i]->setStyleSheet(
                "QPushButton { background-color: rgba(139, 69, 19, 100); "
                "border: none; border-radius: 50px; }"
                );
        } else {
            slotBtns[i]->setStyleSheet(
                "QPushButton { background-color: transparent; "
                "border: none; border-radius: 50px; }"
                "QPushButton:hover { background-color: rgba(139, 69, 19, 80); }"
                "QPushButton:pressed { background-color: rgba(139, 69, 19, 150); }"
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
    if (statusResetTimer) statusResetTimer->stop();
    if (isBrewing) return;

    clearSlots();

    if (brewProgressBar) brewProgressBar->setValue(0);
    updateTaskProgressLabel();
    setOperationEnabled(true);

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
    for (int i = qMax(0, slotIndex); i < SLOT_COUNT; ++i) stirCounts[i] = 0;
}

int BrewingPage::firstEmptySlot() const
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotMaterials[i].isEmpty()) return i;
    }
    return SLOT_COUNT;
}

// ==================== 13. 任务进度 ====================

bool BrewingPage::isTaskComplete() const
{
    const TaskDef task = GameData::instance().taskById(currentTaskId);
    if (task.targets.isEmpty()) return false;

    for (const auto &target : task.targets) {
        if (recipeProgress.value(target.first, 0) < target.second) return false;
    }
    return true;
}

void BrewingPage::updateTaskProgressLabel()
{
    if (!topInfoLabel) return;
    const TaskDef task = GameData::instance().taskById(currentTaskId);

    if (task.name.isEmpty()) {
        topInfoLabel->setText(QString("任务 %1：未找到任务数据").arg(currentTaskId));
        return;
    }

    QStringList progressTexts;
    for (const auto &target : task.targets) {
        const Recipe recipe = GameData::instance().recipeById(target.first);
        const QString recipeName = recipe.name.isEmpty() ? target.first : recipe.name;
        progressTexts.append(QString("%1 %2/%3").arg(recipeName).arg(recipeProgress.value(target.first, 0)).arg(target.second));
    }
    topInfoLabel->setText(QString("%1：%2").arg(task.name, progressTexts.join("  |  ")));
}

// ==================== 14. 按钮状态 ====================

void BrewingPage::setOperationEnabled(bool enabled)
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (slotBtns[i]) slotBtns[i]->setEnabled(enabled);
        if (minusBtn[i]) minusBtn[i]->setEnabled(enabled);
        if (plusBtn[i]) plusBtn[i]->setEnabled(enabled);
    }
    for (QPushButton *btn : materialBtns) {
        if (btn) btn->setEnabled(enabled);
    }
    if (stirBtn) stirBtn->setEnabled(enabled);
    if (startBrewBtn) startBrewBtn->setEnabled(enabled);
    if (resetBtn) resetBtn->setEnabled(enabled);
}

void BrewingPage::setNavigationEnabled(bool enabled)
{
    for (QPushButton *btn : navBtns) {
        if (btn) btn->setEnabled(enabled);
    }
}

// ==================== 15. 材料名称映射 ====================

QString BrewingPage::materialDisplayName(const QString &materialId) const
{
    for (int i = 0; i < materialIds.size(); ++i) {
        if (materialIds[i] == materialId) return materialNames[i];
    }
    return materialId;
}