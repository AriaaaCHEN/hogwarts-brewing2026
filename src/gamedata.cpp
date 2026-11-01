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

        // 【校验】配方 id 不能为空，熬制时间必须大于 0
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
            
            // 【校验】槽位只能是 0~3，剂量不能反，原料 id 不能空
            if (rule.slotIndex < 0 || rule.slotIndex > 3 || rule.minDose > rule.maxDose || rule.id.isEmpty()) {
                qWarning() << "校验失败：配方" << r.id << "的原料规则错误！(槽位越界或剂量倒置)";
            }
            
            r.ingredients.append(rule);
        }

        QJsonArray stirArray = obj.value("stirSteps").toArray();
        for (const QJsonValue &stirValue : stirArray) {
            QJsonObject stirObj = stirValue.toObject();
            StirStep step;
            step.afterSlot = stirObj.value("afterSlot").toInt();
            step.times = stirObj.value("times").toInt();
            
            // 【校验】搅拌点触发槽位不能越界，次数至少为 1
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
            
            // 【校验】任务里引用的配方 id 必须存在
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