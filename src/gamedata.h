#ifndef GAMEDATA_H
#define GAMEDATA_H

#include <QString>
#include <QList>
#include <QPair>
#include <QMap>
#include <QJsonArray>
#include <QJsonObject>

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
    QString currentNode;
    QList<QString> unlockedChars;

    // 记录单瓶进度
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
    bool saveToDisk(); // 改为 bool
    bool hasSave();

    void resetSave(); // 👇 彻底重置存档方法

    // ---------- 角色数据（来自 characters.json） ----------
    QString getCharacterName(const QString& charId) const;
    QString getCharacterPersona(const QString& charId) const;
    QString getRandomOpener(const QString& charId) const;

private:
    GameData() = default;
    SaveData m_save;
    QList<Recipe> m_recipes;
    QList<TaskDef> m_tasks;
    QJsonArray m_characters;

    void loadCharacters();
    QJsonObject characterById(const QString& charId) const;
};

#endif // GAMEDATA_H