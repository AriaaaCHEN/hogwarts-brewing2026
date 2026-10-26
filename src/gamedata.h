#ifndef GAMEDATA_H
#define GAMEDATA_H
#include <QString>
#include <QList>
#include <QPair>

// 药水配方结构体
struct Recipe {
    QString id;
    QString name;
    QList<QPair<QString,int>> ingredients; // 原料id -> 目标剂量
    int minDose = 1;
    int maxDose = 10;
    bool orderRequired = false; // 任务二才用
    int brewSeconds = 5;        // 熬制倒计时秒数
};

// 玩家存档结构体
struct SaveData {
    QString house;                 // gryffindor / slytherin / hufflepuff / ravenclaw
    int currentTask = 0;           // 0=教程 1=任务一 2=任务二 3=结局
    QList<QString> unlockedChars;  // 已解锁角色 id
    int stars = 0;
};

class GameData {
public:
    static GameData& instance();
    SaveData& save();
    QList<Recipe> recipes();
    Recipe recipeById(const QString& id);
    
    void loadAll();                // 启动时读 assets/data/*.json
    void saveToDisk();             // 把存档写入 save.json
    bool hasSave();                // 检查有没有存档

private:
    GameData() = default;
    SaveData m_save;
    QList<Recipe> m_recipes;
};
#endif