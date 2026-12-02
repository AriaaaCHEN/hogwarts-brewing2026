#include "gamedata.h"
#include <QFile>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QStringList>
#include <QRandomGenerator>
#include <QDebug>

namespace {

// 判断剧情节点是否真的存在于 story.json，防止坏档把游戏带进空节点
bool storyNodeExists(const QString &nodeId)
{
    if (nodeId.isEmpty()) {
        return false;
    }

    QFile file(":/assets/data/story.json");
    if (!file.open(QIODevice::ReadOnly)) {
        return true; // 资源读不到时不做拦截，别因此废掉存档
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    const QJsonArray nodes = doc.object().value("nodes").toArray();
    for (const QJsonValue &value : nodes) {
        if (value.toObject().value("id").toString() == nodeId) {
            return true;
        }
    }
    return false;
}

// 存档统一放到用户可写目录，避免正式安装到 Program Files 后写不进去
QString userSaveFilePath()
{
    QString dataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (dataDirectory.isEmpty()) {
        dataDirectory = QCoreApplication::applicationDirPath() + "/user_data";
    }

    QDir().mkpath(dataDirectory);
    return QDir(dataDirectory).filePath("save.json");
}

// 老版本把存档写在 exe 旁边，读取时做一次兼容，别让旧档直接消失
QString legacySaveFilePath()
{
    return QCoreApplication::applicationDirPath() + "/save.json";
}

QString effectiveSaveFilePath()
{
    const QString newPath = userSaveFilePath();
    if (QFile::exists(newPath)) {
        return newPath;
    }
    if (QFile::exists(legacySaveFilePath())) {
        return legacySaveFilePath();
    }
    return newPath;
}

} // namespace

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

    // 角色数据单独加载，缺少也不影响主线流程
    loadCharacters();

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
        if (!value.isObject()) {
            qWarning() << "校验失败：配方数据不是对象，已丢弃！";
            continue;
        }

        QJsonObject obj = value.toObject();
        Recipe r;
        r.id = obj.value("id").toString().trimmed();
        r.name = obj.value("name").toString();
        r.color = obj.value("color").toString();
        r.brewSeconds = obj.value("brewSeconds").toInt(5);

        if (r.id.isEmpty()) {
            qWarning() << "校验失败：发现没有 id 的配方，已丢弃！";
            continue;
        }
        if (r.brewSeconds <= 0) {
            qWarning() << "校验失败：配方" << r.id << "的熬制时间不正确，已丢弃！";
            continue;
        }

        bool recipeValid = true;
        QJsonValue ingredientsValue = obj.value("ingredients");
        if (!ingredientsValue.isArray()) {
            qWarning() << "校验失败：配方" << r.id << "的 ingredients 不是数组，已丢弃！";
            continue;
        }

        QJsonArray ingArray = ingredientsValue.toArray();
        for (const QJsonValue &ingValue : ingArray) {
            if (!ingValue.isObject()) {
                recipeValid = false;
                break;
            }

            QJsonObject ingObj = ingValue.toObject();
            IngredientRule rule;
            rule.id = ingObj.value("id").toString().trimmed();
            rule.slotIndex = ingObj.value("slotIndex").toInt(-1);
            rule.minDose = ingObj.value("minDose").toInt(1);
            rule.maxDose = ingObj.value("maxDose").toInt(1);

            if (rule.slotIndex < 0 || rule.slotIndex > 3 ||
                rule.minDose < 0 || rule.maxDose < rule.minDose || rule.id.isEmpty()) {
                qWarning() << "校验失败：配方" << r.id << "的原料规则错误！";
                recipeValid = false;
                break;
            }

            r.ingredients.append(rule);
        }

        if (!recipeValid) {
            qWarning() << "配方" << r.id << "包含非法原料规则，已整体丢弃！";
            continue;
        }

        QJsonValue stirValue = obj.value("stirSteps");
        if (!stirValue.isUndefined() && !stirValue.isArray()) {
            qWarning() << "校验失败：配方" << r.id << "的 stirSteps 不是数组，已丢弃！";
            continue;
        }

        QJsonArray stirArray = stirValue.toArray();
        for (const QJsonValue &stirItem : stirArray) {
            if (!stirItem.isObject()) {
                recipeValid = false;
                break;
            }

            QJsonObject stirObj = stirItem.toObject();
            StirStep step;
            step.afterSlot = stirObj.value("afterSlot").toInt(-2);
            step.times = stirObj.value("times").toInt(0);

            if (step.afterSlot < -1 || step.afterSlot > 3 || step.times < 1) {
                qWarning() << "校验失败：配方" << r.id << "的搅拌规则错误！";
                recipeValid = false;
                break;
            }

            r.stirSteps.append(step);
        }

        if (!recipeValid) {
            qWarning() << "配方" << r.id << "包含非法搅拌规则，已整体丢弃！";
            continue;
        }

        m_recipes.append(r);
    }

    // 2. 解析 Tasks 并检查引用的配方 id 是否存在
    QJsonArray taskArray = rootObj.value("tasks").toArray();
    for (const QJsonValue &value : taskArray) {
        if (!value.isObject()) {
            qWarning() << "校验失败：任务数据不是对象，已丢弃！";
            continue;
        }

        QJsonObject obj = value.toObject();
        TaskDef t;
        t.taskId = obj.value("taskId").toInt(-1);
        t.name = obj.value("name").toString().trimmed();

        if (t.taskId < 0 || t.name.isEmpty()) {
            qWarning() << "校验失败：任务 ID 或名称无效，已丢弃！";
            continue;
        }

        QJsonValue targetsValue = obj.value("targets");
        if (!targetsValue.isArray()) {
            qWarning() << "校验失败：任务" << t.taskId << "的 targets 不是数组，已丢弃！";
            continue;
        }

        bool taskValid = true;
        QJsonArray targetArray = targetsValue.toArray();
        for (const QJsonValue &targetValue : targetArray) {
            if (!targetValue.isObject()) {
                taskValid = false;
                break;
            }

            QJsonObject targetObj = targetValue.toObject();
            QString recipeId = targetObj.value("recipe").toString().trimmed();
            int count = targetObj.value("count").toInt(0);

            bool found = false;
            for (const auto &r : m_recipes) {
                if (r.id == recipeId) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                qWarning() << "校验失败：任务" << t.taskId << "引用了不存在的配方 id:" << recipeId;
                taskValid = false;
                break;
            }
            if (count <= 0) {
                qWarning() << "校验失败：任务" << t.taskId << "的配方数量必须大于0";
                taskValid = false;
                break;
            }

            t.targets.append({recipeId, count});
        }

        if (!taskValid || t.targets.isEmpty()) {
            qWarning() << "任务" << t.taskId << "包含非法目标数据或没有目标，已整体丢弃！";
            continue;
        }

        m_tasks.append(t);
    }

    qDebug() << "成功加载配方:" << m_recipes.size() << "个, 任务:" << m_tasks.size() << "个";
}

// ==================== 角色数据 ====================

void GameData::loadCharacters() {
    m_characters = QJsonArray();

    QFile file(":/assets/data/characters.json");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "错误：无法打开 characters.json！";
        return;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "characters.json 解析失败：" << parseError.errorString();
        return;
    }

    m_characters = doc.object().value("characters").toArray();
    qDebug() << "成功加载角色:" << m_characters.size() << "个";
}

QJsonObject GameData::characterById(const QString& charId) const {
    for (const QJsonValue &value : m_characters) {
        if (!value.isObject()) continue;
        QJsonObject character = value.toObject();
        if (character.value("id").toString() == charId) {
            return character;
        }
    }
    return QJsonObject();
}

QString GameData::getCharacterName(const QString& charId) const {
    const QJsonObject character = characterById(charId);
    const QString name = character.value("name").toString();
    return name.isEmpty() ? QString("对方") : name;
}

QString GameData::getCharacterPersona(const QString& charId) const {
    const QJsonObject character = characterById(charId);
    const QString persona = character.value("persona").toString().trimmed();
    if (persona.isEmpty()) {
        return QString("你是一名霍格沃茨的学生，请自然地与玩家交流。");
    }
    return persona;
}

QString GameData::getRandomOpener(const QString& charId) const {
    const QJsonArray openers = characterById(charId).value("openers").toArray();
    if (openers.isEmpty()) {
        return QString("你好。");
    }
    const int index = QRandomGenerator::global()->bounded(static_cast<int>(openers.size()));
    const QString text = openers.at(index).toString();
    return text.isEmpty() ? QString("你好。") : text;
}


void GameData::resetSave() {    m_save = SaveData();

    // 不仅清空内存，还要删掉磁盘上的 save.json（新旧两个位置都清）
    const QStringList paths = { userSaveFilePath(), legacySaveFilePath() };
    for (const QString &savePath : paths) {
        if (QFile::exists(savePath)) {
            if (!QFile::remove(savePath)) {
                qWarning() << "旧存档删除失败！" << savePath;
            }
        }
    }

    qDebug() << "存档已彻底重置（含磁盘文件）";
}

bool GameData::loadFromDisk() {
    QString savePath = effectiveSaveFilePath();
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
    m_save.currentTask = qBound(0, obj.value("currentTask").toInt(0), 3);

    QString savedNode = obj.value("currentNode").toString();
    if (!savedNode.isEmpty() && !storyNodeExists(savedNode)) {
        qWarning() << "存档里的剧情节点不存在，已清除：" << savedNode;
        savedNode.clear();
    }
    m_save.currentNode = savedNode;

    m_save.unlockedChars.clear();
    for (const QJsonValue &c : obj.value("unlockedChars").toArray()) {
        if (c.isString() && !c.toString().isEmpty()) {
            m_save.unlockedChars.append(c.toString());
        }
    }

    m_save.bottleProgress.clear();
    QJsonObject progressObj = obj.value("bottleProgress").toObject();
    for (auto it = progressObj.begin(); it != progressObj.end(); ++it) {
        if (!it.value().isDouble()) {
            continue;
        }
        if (recipeById(it.key()).id.isEmpty()) {
            qWarning() << "存档里的配方不存在，已忽略：" << it.key();
            continue;
        }
        int count = it.value().toInt(-1);
        if (count >= 0) {
            m_save.bottleProgress[it.key()] = count;
        } else {
            qWarning() << "存档中的瓶数为负数或无效，已忽略：" << it.key();
        }
    }

    return true;
}

bool GameData::saveToDisk() {    QJsonObject saveObj;
    saveObj["house"] = m_save.house;
    saveObj["currentTask"] = m_save.currentTask;
    saveObj["currentNode"] = m_save.currentNode;

    QJsonArray charArray;
    for (const QString &c : m_save.unlockedChars) charArray.append(c);
    saveObj["unlockedChars"] = charArray;

    QJsonObject progressObj;
    for (auto it = m_save.bottleProgress.begin(); it != m_save.bottleProgress.end(); ++it) {
        if (it.value() >= 0) {
            progressObj[it.key()] = it.value();
        }
    }
    saveObj["bottleProgress"] = progressObj;

    QString savePath = userSaveFilePath();
    QSaveFile file(savePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "存档文件打开失败：" << file.errorString();
        return false;
    }

    QByteArray data = QJsonDocument(saveObj).toJson();
    qint64 bytes = file.write(data);
    if (bytes != data.size()) {
        qWarning() << "存档写入失败：" << file.errorString();
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        qWarning() << "存档提交失败：" << file.errorString();
        return false;
    }

    return true;
}

bool GameData::hasSave() {
    QString savePath = effectiveSaveFilePath();
    QFile file(savePath);
    if (!file.exists()) return false;

    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    // 和 loadFromDisk 用同一套有效性规则，坏档就别显示「继续游戏」
    QJsonObject obj = doc.object();
    QString house = obj.value("house").toString();
    if (house != "gryffindor" && house != "slytherin" && house != "ravenclaw" && house != "hufflepuff") {
        return false;
    }

    const int task = obj.value("currentTask").toInt(0);
    if (task < 0 || task > 3) {
        return false;
    }

    const QString node = obj.value("currentNode").toString();
    if (!node.isEmpty() && !storyNodeExists(node)) {
        return false;
    }

    return true;
}
