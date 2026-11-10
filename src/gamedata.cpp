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
    for (const auto &r : m_recipes) if (r.id == id) return r;
    return Recipe{};
}

TaskDef GameData::taskById(int taskId) {
    for (const auto &t : m_tasks) if (t.taskId == taskId) return t;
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
    
    // 1. 解析 Recipes 并做字段级校验
    QJsonArray recipeArray = rootObj.value("recipes").toArray();
    for (const QJsonValue &value : recipeArray) {
        QJsonObject obj = value.toObject();
        Recipe r;
        r.id = obj.value("id").toString();
        r.name = obj.value("name").toString();
        r.color = obj.value("color").toString();
        r.brewSeconds = obj.value("brewSeconds").toInt(5);

        if (r.id.isEmpty()) {
            qWarning() << "校验失败：发现没有 id 的配方！";
            continue;
        }
        if (r.brewSeconds <= 0) {
            qWarning() << "校验失败：配方" << r.id << "的熬制时间不正确！";
        }

        QJsonArray ingArray = obj.value("ingredients").toArray();
        for (const QJsonValue &ingValue : ingArray) {
            QJsonObject ingObj = ingValue.toObject();
            IngredientRule rule;
            rule.id = ingObj.value("id").toString();
            rule.slotIndex = ingObj.value("slotIndex").toInt();
            rule.minDose = ingObj.value("minDose").toInt();
            rule.maxDose = ingObj.value("maxDose").toInt();
            
            if (rule.slotIndex < 0 || rule.slotIndex > 3 || rule.minDose > rule.maxDose || rule.id.isEmpty()) {
                qWarning() << "校验失败：配方" << r.id << "的原料规则错误！";
            }
            
            r.ingredients.append(rule);
        }

        QJsonArray stirArray = obj.value("stirSteps").toArray();
        for (const QJsonValue &stirValue : stirArray) {
            QJsonObject stirObj = stirValue.toObject();
            StirStep step;
            step.afterSlot = stirObj.value("afterSlot").toInt();
            step.times = stirObj.value("times").toInt();
            
            if (step.afterSlot < -1 || step.afterSlot > 3 || step.times < 1) {
                qWarning() << "校验失败：配方" << r.id << "的搅拌规则错误！";
            }
            
            r.stirSteps.append(step);
        }
        m_recipes.append(r);
    }

    // 2. 解析 Tasks 并检查引用的配方 id 是否存在
    QJsonArray taskArray = rootObj.value("tasks").toArray();
    for (const QJsonValue &value : taskArray) {
        QJsonObject obj = value.toObject();
        TaskDef t;
        t.taskId = obj.value("taskId").toInt();
        t.name = obj.value("name").toString();
        
        QJsonArray targetArray = obj.value("targets").toArray();
        for (const QJsonValue &targetValue : targetArray) {
            QJsonObject targetObj = targetValue.toObject();
            QString recipeId = targetObj.value("recipe").toString();
            int count = targetObj.value("count").toInt();
            
            bool found = false;
            for (const auto &r : m_recipes) {
                if (r.id == recipeId) { found = true; break; }
            }
            if (!found) {
                qWarning() << "校验失败：任务" << t.taskId << "引用了不存在的配方 id:" << recipeId;
            }
            if (count <= 0) {
                qWarning() << "校验失败：任务" << t.taskId << "的配方数量必须大于0";
            }

            t.targets.append({recipeId, count});
        }
        m_tasks.append(t);
    }

    qDebug() << "成功加载配方:" << m_recipes.size() << "个, 任务:" << m_tasks.size() << "个";
}

void GameData::resetSave() {
    m_save = SaveData();
    
    // 👇 新增：不仅清空内存，还要删掉磁盘上的 save.json
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    if (QFile::exists(savePath)) {
        QFile::remove(savePath);
    }
    
    qDebug() << "存档已彻底重置（含磁盘文件）";
}

bool GameData::loadFromDisk() {
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    if (!file.open(QIODevice::ReadOnly)) {
        resetSave(); // 无存档，重置内存
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "存档损坏，重置内存";
        resetSave(); // 存档损坏，重置内存
        return false;
    }

    QJsonObject obj = doc.object();
    
    // 校验 house
    QString house = obj.value("house").toString();
    if (house != "gryffindor" && house != "slytherin" && house != "ravenclaw" && house != "hufflepuff") {
        resetSave();
        return false;
    }

    m_save.house = house;
    m_save.currentTask = obj.value("currentTask").toInt(0);
    m_save.stars = qMax(0, obj.value("stars").toInt(0));
    m_save.currentTaskStars = qMax(0, obj.value("currentTaskStars").toInt(3));

    m_save.unlockedChars.clear();
    for (const QJsonValue &c : obj.value("unlockedChars").toArray()) {
        m_save.unlockedChars.append(c.toString());
    }

    m_save.bottleProgress.clear();
    QJsonObject progressObj = obj.value("bottleProgress").toObject();
    for (auto it = progressObj.begin(); it != progressObj.end(); ++it) {
        int count = it.value().toInt();
        if (count >= 0) m_save.bottleProgress[it.key()] = count; // 瓶数非负校验
    }

    return true;
}

bool GameData::saveToDisk() {
    QJsonObject saveObj;
    saveObj["house"] = m_save.house;
    saveObj["currentTask"] = m_save.currentTask;
    saveObj["stars"] = m_save.stars;
    saveObj["currentTaskStars"] = m_save.currentTaskStars;
    
    QJsonArray charArray;
    for (const QString &c : m_save.unlockedChars) charArray.append(c);
    saveObj["unlockedChars"] = charArray;

    QJsonObject progressObj;
    for (auto it = m_save.bottleProgress.begin(); it != m_save.bottleProgress.end(); ++it) {
        progressObj[it.key()] = it.value();
    }
    saveObj["bottleProgress"] = progressObj;

    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QString tempPath = savePath + ".tmp"; // 用临时文件保护

    QFile file(tempPath);
    if (file.open(QIODevice::WriteOnly)) {
        qint64 bytes = file.write(QJsonDocument(saveObj).toJson());
        file.close();
        if (bytes > 0) {
            QFile::remove(savePath);
            if (QFile::rename(tempPath, savePath)) {
                return true;
            }
        }
    }
    qWarning() << "存档保存失败！";
    return false;
}

bool GameData::hasSave() {
    QString savePath = QCoreApplication::applicationDirPath() + "/save.json";
    QFile file(savePath);
    if (!file.exists()) return false;
    
    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    // 严格校验
    QJsonObject obj = doc.object();
    QString house = obj.value("house").toString();
    return (house == "gryffindor" || house == "slytherin" || house == "ravenclaw" || house == "hufflepuff");
}