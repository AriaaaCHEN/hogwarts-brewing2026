#include "gamedata.h"

GameData& GameData::instance() {
    static GameData inst;
    return inst;
}
SaveData& GameData::save() { return m_save; }
QList<Recipe> GameData::recipes() { return m_recipes; }
Recipe GameData::recipeById(const QString& id) {
    for (const auto &r : m_recipes) if (r.id == id) return r;
    return Recipe{};
}
void GameData::loadAll() {}
void GameData::saveToDisk() {}
bool GameData::hasSave() { return false; }