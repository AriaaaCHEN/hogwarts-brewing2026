#ifndef GAMEDATA_H
#define GAMEDATA_H
#include <QString>
#include <QList>
#include <QPair>

// 一条原料规则：必须放指定槽位，剂量须在 [minDose, maxDose] 内
struct IngredientRule {
    QString id; // 原料 id，如 nettle / snake_fang
    int slotIndex; // 必须放第几槽（0~3），固定槽位
    int minDose = 1;
    int maxDose = 1;
};

// 一个搅拌点：放入 afterSlot 槽的原料后，需要搅拌 times 次（可重试）
struct StirStep {
    int afterSlot = -1; // 第几槽原料放入后触发；-1 表示无
    int times = 1; // 需要搅拌几次
};

struct Recipe {
    QString id; // 真实配方 id，如 nettles_worm
    QString name;
    QString color; // 药水颜色，对应 C 的图名
    int brewSeconds = 5; // 熬制倒计时秒数
    QList<IngredientRule> ingredients; // 固定槽位原料规则
    QList<StirStep> stirSteps; // 搅拌点（可为空）
};

// 任务定义：一个任务 = 若干配方各做几瓶
struct TaskDef {
    int taskId = 0; // 0=教程 1=任务一 2=任务二
    QString name;
    QList<QPair<QString,int>> targets; // recipeId -> 需要几瓶
};

struct SaveData {
    QString house;
    int currentTask = 0;
    QList<QString> unlockedChars;
    int stars = 0;
};

class GameData {
public:
    static GameData& instance();
    SaveData& save();
    QList<Recipe> recipes();
    Recipe recipeById(const QString& id);
    QList<TaskDef> tasks();
    TaskDef taskById(int taskId);
    
    void loadAll(); // 启动时读 assets/data/*.json
    bool loadFromDisk(); // 读 save.json
    void saveToDisk(); // 写 save.json
    bool hasSave(); // 存档存在且格式有效

private:
    GameData() = default;
    SaveData m_save;
    QList<Recipe> m_recipes;
    QList<TaskDef> m_tasks;
};
#endif