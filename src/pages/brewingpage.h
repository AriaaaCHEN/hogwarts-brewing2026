#ifndef BREWINGPAGE_H
#define BREWINGPAGE_H

#include <QWidget>
#include <QList>
#include <QString>
#include <QStringList>
#include <QTimer>

class QLabel;
class QPushButton;
class QProgressBar;

class BrewingPage : public QWidget
{
    Q_OBJECT

public:
    explicit BrewingPage(QWidget *parent = nullptr);
    void setupTask(int taskId);

signals:
    void potionBrewed(const QString &recipeId, bool success);
    void taskFinished(int taskId, int stars);
    void requestBack();

    // 【新增】右上角导航信号
    void navMenuClicked();
    void navTaskClicked();
    void navDialogClicked();

public slots:
    void startBrewing();

private slots:
    void onSlotClicked();
    void onMaterialClicked(const QString &materialName);
    void onDoseMinusClicked();
    void onDosePlusClicked();
    void onBrewTimerTimeout();

private:
    QLabel *topInfoLabel = nullptr;
    QPushButton *navBtns[3] = {nullptr}; // 0:菜单, 1:任务, 2:对话

    QList<QPushButton *> materialBtns;
    QStringList materialNames;

    static constexpr int SLOT_COUNT = 4;
    QPushButton *slotBtns[SLOT_COUNT] = {nullptr};
    QPushButton *minusBtn[SLOT_COUNT] = {nullptr};
    QLabel *doseLabel[SLOT_COUNT] = {nullptr};
    QPushButton *plusBtn[SLOT_COUNT] = {nullptr};

    QPushButton *startBrewBtn = nullptr;
    QProgressBar *brewProgressBar = nullptr;
    QTimer *brewTimer = nullptr;

    int currentTaskId = 0;

    // 任务进度计数
    int currentBottleCount = 0;
    int targetBottleCount = 1;

    QString slotMaterials[SLOT_COUNT] = {};
    int slotDoses[SLOT_COUNT] = {0, 0, 0, 0};
    int selectedSlotIndex = -1;

    bool isBrewing = false;
    int remainingSeconds = 0;
    int totalBrewSeconds = 0;

    void updateSlotHighlight();
    void updateSlotDisplay(int slotIndex);
    void updateDoseColor(int slotIndex); // 【新增】变红辅助函数
    void clearSlots();
    int getBrewDuration() const;
    bool checkRecipe() const;
};

#endif // BREWINGPAGE_H