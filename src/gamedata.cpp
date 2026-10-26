#include "gamedata.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCoreApplication>
#include <QDebug>

GameData& GameData::instance() {
    static GameData inst;
    return inst;
}

SaveData& GameData::save() { return m_save; }
QList<Recipe> GameData::recipes() { return m_recipes; }

Recipe GameData::recipeById(const QString& id) {
    for (const auto &r : m_recipes) {
        if (r.id == id) return r;
    }
    return Recipe{}; // 找不到就返回一个空配方
}

// ================= 核心：读取 JSON =================
void GameData::loadAll() {
    m_recipes.clear();

    // 注意：这里的路径 ":/assets/data/recipes.json" 是 Qt 特有的资源路径
    QFile file(":/assets/data/recipes.json");
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "错误：无法打开 recipes.json！";
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject rootObj = doc.object();
    
    // 任务单说 D 的文件里有一个 "recipes" 数组
    QJsonArray recipeArray = rootObj.value("recipes").toArray();

    for (const QJsonValue &value : recipeArray) {
        QJsonObject obj = value.toObject();
        Recipe r;
        r.id = obj.value("id").toString();
        r.name = obj.value("name").toString();
        r.minDose = obj.value("minDose").toInt(1);
        r.maxDose = obj.value("maxDose").toInt(10);
        r.orderRequired = obj.value("orderRequired").toBool(false);
        r.brewSeconds = obj.value("brewSeconds").toInt(5);

        // 解析 ingredients 数组
        QJsonArray ingArray = obj.value("ingredients").toArray();
        for (const QJsonValue &ingValue : ingArray) {
            QJsonObject ingObj = ingValue.toObject();
            QString ingId = ingObj.value("id").toString();
            int dose = ingObj.value("dose").toInt();
            r.ingredients.append({ingId, dose});
        }
        m_recipes.append(r);
    }
    
    qDebug() << "成功加载配方数量：" << m_recipes.size();
}

// ================= 核心：写入存档 =================
void GameData::saveToDisk() {
    QJsonObject saveObj;
    saveObj["house"] = m_save.house;
    saveObj["currentTask"] = m_save.currentTask;
    saveObj["stars"] = m_save.stars;
    
    QJsonArray charArray;
    for (const QString &c : m_save.unlockedChars) {
        charArray.append(c);
    }
    saveObj["unlockedChars"] = charArray;

    // 存档写在 exe 同级的目录下
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(saveObj).toJson());
        file.close();
    }
}

bool GameData::hasSave() {
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    return file.exists();
}