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
    void taskFinished(int taskId, int stars);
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
    void onResetClicked();

private:
    static constexpr int SLOT_COUNT = 4;

    QLabel *bgLabel = nullptr; // 👈 背景图 QLabel
    QLabel *topInfoLabel = nullptr;
    QLabel *starLabel = nullptr;
    QLabel *stirHintLabel = nullptr;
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

    int currentTaskId = 0;
    int currentTaskStars = 3;
    QMap<QString, int> recipeProgress;

    QString slotMaterials[SLOT_COUNT];
    int slotDoses[SLOT_COUNT] = {0, 0, 0, 0};
    int stirCounts[SLOT_COUNT] = {0, 0, 0, 0};
    int selectedSlotIndex = -1;

    bool isBrewing = false;
    bool isPaused = false;
    bool currentTaskCompleted = false;
    int remainingSeconds = 0;
    int totalBrewSeconds = 0;

    unsigned long long stirHintGeneration = 0;

    void updateSlotHighlight();
    void updateSlotDisplay(int slotIndex);
    void updateDoseColor(int slotIndex);
    void updateTaskProgressLabel();
    void updateStarDisplay();
    void setOperationEnabled(bool enabled);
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
    QString identifyRecipeId() const;
    QString identifyRecipeIdLoose() const;
    bool checkRecipe(QString &recipeId) const;
    int getBrewDuration(const QString &recipeId) const;

    bool isTaskComplete() const;
    bool isRecipeTargetComplete(const QString &recipeId) const;
    QString materialDisplayName(const QString &materialId) const;
};

#endif // BREWINGPAGE_H