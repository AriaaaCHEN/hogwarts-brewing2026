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

Recipe GameData::recipeById(const QString& id) const {
    for (const auto &r : m_recipes) if (r.id == id) return r;
    return Recipe{};
}

TaskDef GameData::taskById(int taskId) const {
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

            // afterSlot 必须指向真实槽位：运行时的搅拌和判定都不接受 -1，
            // 这里提前拒绝，避免出现「JSON 能加载、实际永远做不成」的配方。
            if (step.afterSlot < 0 || step.afterSlot > 3 || step.times < 1) {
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

    // 不仅清空内存，还要删掉磁盘上的 save.json（新旧两个位置都清）。
    // .migrated 是 saveToDisk() 把旧档改名留底产生的备份，
    // 玩家点「新游戏」时要一起清掉，否则旧进度会一直躺在 exe 目录里。
    const QStringList paths = {
        userSaveFilePath(),
        legacySaveFilePath(),
        legacySaveFilePath() + ".migrated"
    };
    for (const QString &savePath : paths) {
        if (QFile::exists(savePath)) {
            if (!QFile::remove(savePath)) {
                qWarning() << "旧存档删除失败！" << savePath;
            }
        }
    }

    qDebug() << "存档已彻底重置（含磁盘文件与迁移备份）";
}

int GameData::maxRequiredCount(const QString &recipeId) const
{
    // 仅作参考查询：跨任务取该配方的最大需求数量。
    // 存档校验已经改为按 currentTask 口径，不能再把这个值当成当前任务上限。
    int maxCount = 0;
    for (const TaskDef &task : m_tasks) {
        for (const auto &target : task.targets) {
            if (target.first == recipeId) {
                maxCount = qMax(maxCount, target.second);
            }
        }
    }
    return maxCount;
}

bool GameData::buildSaveFromJson(const QJsonObject &obj,
                                 SaveData &out,
                                 bool verbose) const
{
    out = SaveData();

    const QString house = obj.value("house").toString();
    if (house != "gryffindor" && house != "slytherin"
        && house != "ravenclaw" && house != "hufflepuff") {
        if (verbose) qWarning() << "存档里的学院无效，已拒绝：" << house;
        return false;
    }
    out.house = house;

    const QJsonValue taskValue = obj.value("currentTask");
    out.currentTask = 0;

    if (!taskValue.isUndefined()) {
        if (!taskValue.isDouble()) {
            if (verbose) qWarning() << "存档里的 currentTask 不是数字，已拒绝";
            return false;
        }

        // 不能再用 qBound 把 99 夹成 3、把 -1 夹成 0：
        // 越界值会被 continueGame() 误判成「已通关」或「新手任务」。
        const double rawTask = taskValue.toDouble();
        const int taskInt = taskValue.toInt(-1);
        if (rawTask != static_cast<double>(taskInt)
            || taskInt < 0 || taskInt > 3) {
            if (verbose) {
                qWarning() << "存档里的 currentTask 不在 0-3 范围内，已拒绝："
                           << rawTask;
            }
            return false;
        }
        out.currentTask = taskInt;
    }

    const QJsonValue nodeValue = obj.value("currentNode");
    if (!nodeValue.isUndefined() && !nodeValue.isString()) {
        if (verbose) qWarning() << "存档里的 currentNode 不是字符串，已拒绝";
        return false;
    }

    QString savedNode = nodeValue.toString();
    if (!savedNode.isEmpty() && !storyNodeExists(savedNode)) {
        if (verbose) qWarning() << "存档里的剧情节点不存在，已清除：" << savedNode;
        savedNode.clear();
    }
    out.currentNode = savedNode;

    for (const QJsonValue &c : obj.value("unlockedChars").toArray()) {
        if (c.isString() && !c.toString().isEmpty()) {
            out.unlockedChars.append(c.toString());
        }
    }

    const QJsonObject progressObj = obj.value("bottleProgress").toObject();

    // 瓶数必须按「当前任务」的口径校验，不能再用跨所有任务的最大需求数。
    // 反例：calming_draught 在任务 0 只要 1 瓶、任务 1 要 2 瓶，
    // 若 currentTask=0 的存档里写着 2 瓶，旧的全局上限会放行，
    // 恢复后 setupTask(0) 就把它当成「任务已完成」直接推进。
    // 现在只保留当前任务 targets 里出现的配方，并按该任务的目标数截断。
    QMap<QString, int> currentTargets;
    const TaskDef currentTaskDef = taskById(out.currentTask);
    for (const auto &target : currentTaskDef.targets) {
        currentTargets.insert(target.first, target.second);
    }

    for (auto it = progressObj.begin(); it != progressObj.end(); ++it) {
        if (!it.value().isDouble()) {
            continue;
        }
        if (recipeById(it.key()).id.isEmpty()) {
            if (verbose) qWarning() << "存档里的配方不存在，已忽略：" << it.key();
            continue;
        }

        const int count = it.value().toInt(-1);
        if (count < 0) {
            if (verbose) qWarning() << "存档中的瓶数为负数或无效，已忽略：" << it.key();
            continue;
        }

        // 当前任务不需要的配方进度一律丢弃：它既不该出现在存档里，
        // 留着也会在切任务后和新进度混在一起。
        if (!currentTargets.contains(it.key())) {
            if (verbose) {
                qWarning() << "存档中的配方不属于当前任务，已忽略："
                           << it.key() << "，当前任务：" << out.currentTask;
            }
            continue;
        }

        // 瓶数不能超过当前任务对该配方的目标数
        const int maxCount = currentTargets.value(it.key());
        int clamped = count;
        if (maxCount > 0 && count > maxCount) {
            clamped = maxCount;
            if (verbose) {
                qWarning() << "存档中的瓶数超过当前任务目标，已截断："
                           << it.key() << count << "->" << clamped
                           << "，当前任务：" << out.currentTask;
            }
        }
        out.bottleProgress[it.key()] = clamped;
    }

    return true;
}

bool GameData::loadFromDisk() {
    QString savePath = effectiveSaveFilePath();
    QFile file(savePath);
    if (!file.open(QIODevice::ReadOnly)) {
        // 没有可读存档时只清内存，不动磁盘文件
        m_save = SaveData();
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "存档损坏，重置内存";
        m_save = SaveData();
        return false;
    }

    SaveData loaded;
    if (!buildSaveFromJson(doc.object(), loaded, true)) {
        qWarning() << "存档内容校验失败，重置内存";
        m_save = SaveData();
        return false;
    }

    m_save = loaded;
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

    // 新存档已经落盘成功，把 exe 旁边的旧档改名留底。
    // 直接删掉风险太大，但也不能让它继续冒充「可用存档」，
    // 否则新档哪天损坏，会悄悄回退到很旧的进度。
    const QString legacyPath = legacySaveFilePath();
    if (QFile::exists(legacyPath)) {
        const QString backupPath = legacyPath + ".migrated";
        if (QFile::exists(backupPath) && !QFile::remove(backupPath)) {
            qWarning() << "旧存档备份文件无法覆盖：" << backupPath;
        }
        if (QFile::rename(legacyPath, backupPath)) {
            qInfo() << "旧存档已迁移备份：" << backupPath;
        } else {
            qWarning() << "旧存档备份失败，仍保留原文件：" << legacyPath;
        }
    }

    return true;
}

bool GameData::hasSave() {
    QFile file(effectiveSaveFilePath());
    if (!file.exists()) return false;

    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    // 与 loadFromDisk 共用同一套校验规则，避免「能继续」却读不进来
    SaveData probe;
    return buildSaveFromJson(doc.object(), probe, false);
}
