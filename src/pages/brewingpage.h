#ifndef BREWINGPAGE_H
#define BREWINGPAGE_H

#include <QWidget>
#include <QList>
#include <QString>
#include <QStringList>
#include <QMap>
#include <QTimer>
#include "gamedata.h"

class QLabel;
class QPushButton;
class QProgressBar;
class QHideEvent;
class QShowEvent;

class BrewingPage : public QWidget
{
    Q_OBJECT

public:
    explicit BrewingPage(QWidget *parent = nullptr);

    void setupTask(int taskId);

public slots:
    void startBrewing();
    void pauseBrewing();

signals:
    void potionBrewed(const QString &recipeId, bool success);
    void taskFinished(int taskId);
    void requestBack();
    void navMenuClicked();
    void navTaskClicked();
    void navDialogClicked();

protected:
    void hideEvent(QHideEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void onSlotClicked();
    void onMaterialClicked(const QString &materialId);
    void onDoseMinusClicked();
    void onDosePlusClicked();
    void onStirClicked();
    void onBrewTimerTimeout();
    void onResultTimeout();
    void onResetClicked();

private:
    static constexpr int SLOT_COUNT = 4;

    QLabel *bgLabel = nullptr; // 背景图 QLabel
    QLabel *topInfoLabel = nullptr;
    QLabel *resultImageLabel = nullptr; // 药水图展示位
    QPushButton *navBtns[3] = {nullptr, nullptr, nullptr};

    QList<QPushButton *> materialBtns;
    QStringList materialNames;
    QStringList materialIds;

    QPushButton *slotBtns[SLOT_COUNT] = {nullptr, nullptr, nullptr, nullptr};
    QPushButton *minusBtn[SLOT_COUNT] = {nullptr, nullptr, nullptr, nullptr};
    QLabel *doseLabel[SLOT_COUNT] = {nullptr, nullptr, nullptr, nullptr};
    QPushButton *plusBtn[SLOT_COUNT] = {nullptr, nullptr, nullptr, nullptr};

    QPushButton *stirBtn = nullptr;
    QPushButton *startBrewBtn = nullptr;
    QPushButton *resetBtn = nullptr;
    QProgressBar *brewProgressBar = nullptr;
    QTimer *brewTimer = nullptr;
    QTimer *statusResetTimer = nullptr;
    QTimer *resultTimer = nullptr;

    // setupTask() 恢复「瓶数已达标、任务尚未推进」的存档时，
    // 会用这个计时器补发一次 taskFinished。
    // 必须是成员计时器，hideEvent()/cancelPendingResult() 才能停掉，
    // 不能用 QTimer::singleShot 排队，否则切页或开新游戏后旧信号仍会执行。
    QTimer *autoAdvanceTimer = nullptr;

    // 结算结果延迟展示期间，玩家可能切页、返回标题或开新游戏，
    // 这些挂起动作必须在离开操作台时取消，不能事后再把玩家拽回旧剧情。
    enum class PendingResult {
        None,
        ContinueAfterSuccess,
        FailedStory,
        TaskComplete
    };
    PendingResult pendingResult = PendingResult::None;
    QString pendingRecipeId;
    int pendingTaskId = 0;

    int currentTaskId = 0;
    QMap<QString, int> recipeProgress;

    QString slotMaterials[SLOT_COUNT];
    int slotDoses[SLOT_COUNT] = {0, 0, 0, 0};
    int stirCounts[SLOT_COUNT] = {0, 0, 0, 0};
    int selectedSlotIndex = -1;

    bool isBrewing = false;
    bool isPaused = false;
    int remainingSeconds = 0;
    int totalBrewSeconds = 0;

    void updateSlotHighlight();
    void updateSlotDisplay(int slotIndex);
    void updateDoseColor(int slotIndex);
    void updateTaskProgressLabel();
    void setOperationEnabled(bool enabled);
    void setNavigationEnabled(bool enabled);
    void clearSlots();
    void clearSlotsAfter(int slotIndex);
    void resetStirProgressFrom(int slotIndex);

    int firstEmptySlot() const;

    bool isMaterialAlreadyPlaced(
        const QString &materialId,
        int excludeSlotIndex = -1
        ) const;

    bool canPlaceNextIngredient(int slotIndex, const QString &materialId);

    Recipe findPartialRecipe() const;
    QString identifyRecipeIdLoose() const;
    bool checkRecipe(QString &recipeId) const;
    int getBrewDuration(const QString &recipeId) const;

    bool isTaskComplete() const;
    QString materialDisplayName(const QString &materialId) const;

    void scheduleResult(PendingResult kind, const QString &recipeId, int taskId);
    void cancelPendingResult();
};

#endif // BREWINGPAGE_H