#ifndef GAMEDATA_H
#define GAMEDATA_H
#include <QString>
#include <QList>
#include <QPair>

struct Recipe {
    QString id;
    QString name;
    QList<QPair<QString,int>> ingredients;
    int minDose = 1;
    int maxDose = 10;
    bool orderRequired = false;
    int brewSeconds = 5;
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
    void loadAll();
    void saveToDisk();
    bool hasSave();
private:
    GameData() = default;
    SaveData m_save;
    QList<Recipe> m_recipes;
};
#endif