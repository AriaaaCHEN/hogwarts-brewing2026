#ifndef GAMEDATA_H
#define GAMEDATA_H

#include <QString>
#include <QList>
#include <QPair>
#include <QMap> // 👈 这里包含了 QMap

struct IngredientRule {
    QString id;
    int slotIndex;
    int minDose = 1;
    int maxDose = 1;
};

struct StirStep {
    int afterSlot = -1;
    int times = 1;
};

struct Recipe {
    QString id;
    QString name;
    QString color;
    int brewSeconds = 5;
    QList<IngredientRule> ingredients;
    QList<StirStep> stirSteps;
};

struct TaskDef {
    int taskId = 0;
    QString name;
    QList<QPair<QString, int>> targets;
};

// 星级评分规则（供 B 的 BrewingPage 和你的 MainWindow 使用）
struct StarRule {
    int maxStars = 3;
    int failPenalty = 1; // 失败一次扣几星
};

struct SaveData {
    QString house;
    int currentTask = 0;
    QList<QString> unlockedChars;
    int stars = 0;
    
    // 👇 就是这行！用于记录单瓶进度
    QMap<QString, int> bottleProgress; 
};

class GameData {
public:
    static GameData& instance();
    SaveData& save();
    QList<Recipe> recipes();
    Recipe recipeById(const QString& id);
    QList<TaskDef> tasks();
    TaskDef taskById(int taskId);

    void loadAll();
    bool loadFromDisk();
    void saveToDisk();
    bool hasSave();

private:
    GameData() = default;
    SaveData m_save;
    QList<Recipe> m_recipes;
    QList<TaskDef> m_tasks;
};

#endif // GAMEDATA_H