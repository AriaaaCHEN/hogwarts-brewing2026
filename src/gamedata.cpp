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

// ================= 核心：读取 JSON =================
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

    // 【任务单要求】：检查解析是否成功
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON 解析失败:" << parseError.errorString();
        return;
    }

    QJsonObject rootObj = doc.object();
    if (!rootObj.contains("recipes") || !rootObj.contains("tasks")) {
        qWarning() << "JSON 格式错误：缺少 recipes 或 tasks 节点";
        return;
    }

    // 1. 解析 Recipes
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

    // 2. 解析 Tasks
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

// ================= 核心：存档逻辑 =================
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

    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    if (file.open(QIODevice::WriteOnly)) {
        qint64 bytes = file.write(QJsonDocument(saveObj).toJson());
        file.close();
        // 【任务单要求】：检查实际写入是否成功
        if (bytes <= 0) {
            qWarning() << "存档写入失败！";
        }
    } else {
        qWarning() << "无法打开 save.json 进行写入！";
    }
}

// 【任务单要求】：不只查存在性，还查有效性
bool GameData::hasSave() {
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    if (!file.exists()) return false;
    
    if (!file.open(QIODevice::ReadOnly)) return false;
    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        return false; // 文件损坏
    }
    
    return doc.object().contains("house"); // 检查关键字段是否存在
}

bool GameData::loadFromDisk() {
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false; // 没有存档文件
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return false; // 文件损坏
    }

    QJsonObject obj = doc.object();
    
    // 恢复数据
    m_save.house = obj.value("house").toString();
    m_save.currentTask = obj.value("currentTask").toInt(0);
    m_save.stars = obj.value("stars").toInt(0);
    
    m_save.unlockedChars.clear();
    QJsonArray charArray = obj.value("unlockedChars").toArray();
    for (const QJsonValue &c : charArray) {
        m_save.unlockedChars.append(c.toString());
    }

    return true;
}