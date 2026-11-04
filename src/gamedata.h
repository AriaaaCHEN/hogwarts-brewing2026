#ifndef GAMEDATA_H
#define GAMEDATA_H

#include <QString>
#include <QList>
#include <QPair>
#include <QMap>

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

struct SaveData {
    QString house;
    int currentTask = 0;
    QList<QString> unlockedChars;
    int stars = 0;
    
    // 记录单瓶进度
    QMap<QString, int> bottleProgress; 
    
    // 👇 新增：B要求的当前任务星级（初始为3）
    int currentTaskStars = 3; 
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
    bool saveToDisk(); // 改为 bool
    bool hasSave();
    
    void resetSave(); // 👇 新增：彻底重置存档方法

private:
    GameData() = default;
    SaveData m_save;
    QList<Recipe> m_recipes;
    QList<TaskDef> m_tasks;
};

#endif // GAMEDATA_H