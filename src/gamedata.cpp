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
QList<TaskDef> GameData::tasks() { return m_tasks; }

Recipe GameData::recipeById(const QString& id) {
    for (const auto &r : m_recipes) {
        if (r.id == id) return r;
    }
    return Recipe{};
}

TaskDef GameData::taskById(int taskId) {
    for (const auto &t : m_tasks) {
        if (t.taskId == taskId) return t;
    }
    return TaskDef{};
}

void GameData::loadAll() {
    m_recipes.clear();
    m_tasks.clear();

    QFile file(":/assets/data/recipes.json");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "错误：无法打开 recipes.json！";
        return;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "JSON 解析失败或根节点不是对象:" << parseError.errorString();
        return;
    }

    QJsonObject rootObj = doc.object();
    
    QJsonArray recipeArray = rootObj.value("recipes").toArray();
    for (const QJsonValue &value : recipeArray) {
        QJsonObject obj = value.toObject();
        Recipe r;
        r.id = obj.value("id").toString();
        r.name = obj.value("name").toString();
        r.color = obj.value("color").toString();
        r.brewSeconds = obj.value("brewSeconds").toInt(5);

        QJsonArray ingArray = obj.value("ingredients").toArray();
        for (const QJsonValue &ingValue : ingArray) {
            QJsonObject ingObj = ingValue.toObject();
            IngredientRule rule;
            rule.id = ingObj.value("id").toString();
            rule.slotIndex = ingObj.value("slotIndex").toInt();
            rule.minDose = ingObj.value("minDose").toInt();
            rule.maxDose = ingObj.value("maxDose").toInt();
            r.ingredients.append(rule);
        }

        QJsonArray stirArray = obj.value("stirSteps").toArray();
        for (const QJsonValue &stirValue : stirArray) {
            QJsonObject stirObj = stirValue.toObject();
            StirStep step;
            step.afterSlot = stirObj.value("afterSlot").toInt();
            step.times = stirObj.value("times").toInt();
            r.stirSteps.append(step);
        }
        m_recipes.append(r);
    }

    QJsonArray taskArray = rootObj.value("tasks").toArray();
    for (const QJsonValue &value : taskArray) {
        QJsonObject obj = value.toObject();
        TaskDef t;
        t.taskId = obj.value("taskId").toInt();
        t.name = obj.value("name").toString();
        
        QJsonArray targetArray = obj.value("targets").toArray();
        for (const QJsonValue &targetValue : targetArray) {
            QJsonObject targetObj = targetValue.toObject();
            t.targets.append({targetObj.value("recipe").toString(), targetObj.value("count").toInt()});
        }
        m_tasks.append(t);
    }
    qDebug() << "成功加载配方:" << m_recipes.size() << "个, 任务:" << m_tasks.size() << "个";
}

bool GameData::loadFromDisk() {
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    QJsonObject obj = doc.object();
    
    m_save.house = obj.value("house").toString();
    m_save.currentTask = obj.value("currentTask").toInt(0);
    m_save.stars = obj.value("stars").toInt(0);
    
    m_save.unlockedChars.clear();
    QJsonArray charArray = obj.value("unlockedChars").toArray();
    for (const QJsonValue &c : charArray) {
        m_save.unlockedChars.append(c.toString());
    }

    // 👇 新增：读取瓶数进度
    m_save.bottleProgress.clear();
    QJsonObject progressObj = obj.value("bottleProgress").toObject();
    for (auto it = progressObj.begin(); it != progressObj.end(); ++it) {
        m_save.bottleProgress[it.key()] = it.value().toInt();
    }

    return true;
}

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

    // 👇 新增：保存瓶数进度
    QJsonObject progressObj;
    for (auto it = m_save.bottleProgress.begin(); it != m_save.bottleProgress.end(); ++it) {
        progressObj[it.key()] = it.value();
    }
    saveObj["bottleProgress"] = progressObj;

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
    if (!file.exists()) return false;
    
    if (!file.open(QIODevice::ReadOnly)) return false;
    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    return (parseError.error == QJsonParseError::NoError && doc.object().contains("house"));
}