#include "sortinghatpage.h"

#include <QLabel>
#include <QPushButton>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonParseError>
#include <QFont>
#include <QDebug>
#include <QCloseEvent>
#include <QtGlobal>

// ================= 构造函数 =================

SortingHatPage::SortingHatPage(QWidget *parent)
    : QWidget(parent)
{
    // 页面背景透明，由外层页面提供背景图
    setStyleSheet("background-color: transparent;");

    // ================= 剧情文字 =================

    textLabel = new QLabel(this);

    textLabel->setAlignment(Qt::AlignCenter);
    textLabel->setWordWrap(true);
    textLabel->setTextInteractionFlags(Qt::NoTextInteraction);

    QFont storyFont("Microsoft YaHei", 20);
    textLabel->setFont(storyFont);

    textLabel->setStyleSheet(
        "QLabel {"
        "    background-color: transparent;"
        "    color: #4A2E15;"
        "}"
        );

    // 读取 JSON 中的剧情内容
    const QString storyText = loadStoryText();

    textLabel->setText(storyText);

    // 判断剧情是否加载成功
    m_storyLoaded = !storyText.startsWith(
        QStringLiteral("数据加载失败")
        );

    // ================= 继续按钮 =================

    continueBtn = new QPushButton("戴上分院帽", this);

    continueBtn->setFont(QFont("Microsoft YaHei", 12));

    continueBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #F5EBD2;"
        "    color: #4A2E15;"
        "    border: 2px solid #8B6F47;"
        "    border-radius: 6px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #E8D7B0;"
        "    border: 2px solid #4A2E15;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #D6C29A;"
        "}"
        );

    // 剧情加载失败时，不允许继续进入答题页面
    continueBtn->setEnabled(m_storyLoaded);

    connect(
        continueBtn,
        &QPushButton::clicked,
        this,
        &SortingHatPage::onContinueClicked
        );

    // 初始化控件位置
    updateLayout();
}

// ================= 固定布局 =================

void SortingHatPage::updateLayout()
{
    // 页面固定尺寸为 1280x720

    // ================= 剧情文字位置 =================

    const int labelW = qMax(1, qRound(1280 * 0.8));

    const int labelH = 250;

    const int labelX = (1280 - labelW) / 2;

    const int labelY = qRound(720 * 0.55);

    textLabel->setGeometry(
        labelX,
        labelY,
        labelW,
        labelH
        );

    // ================= 按钮位置 =================

    const int buttonW = 160;
    const int buttonH = 50;

    const int buttonX = (1280 - buttonW) / 2;

    int buttonY = textLabel->y()
                  + textLabel->height()
                  + 30;

    // 防止按钮超出页面底部
    const int maxButtonY = qMax(0, 720 - buttonH);

    if (buttonY > maxButtonY) {
        buttonY = maxButtonY;
    }

    continueBtn->setGeometry(
        buttonX,
        buttonY,
        buttonW,
        buttonH
        );
}

// ================= 读取 JSON 剧情 =================

QString SortingHatPage::loadStoryText() const
{
    const QString filePath =
        QStringLiteral(":/assets/data/story.json");

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "错误：无法打开分院剧情资源："
                   << filePath;

        qWarning() << "请检查 .qrc 文件是否包含 story.json。";

        return QStringLiteral("数据加载失败：无法读取分院剧情资源。");
    }

    const QByteArray jsonData = file.readAll();

    file.close();

    // ================= 解析 JSON =================

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "错误：分院剧情 JSON 解析失败："
                   << parseError.errorString();

        return QStringLiteral("数据加载失败：分院剧情 JSON 格式错误。");
    }

    // 根节点必须是对象
    if (!document.isObject()) {
        qWarning() << "错误：分院剧情 JSON 的根节点不是对象。";

        return QStringLiteral("数据加载失败：剧情 JSON 数据结构不正确。");
    }

    const QJsonObject rootObject = document.object();

    const QJsonValue nodesValue = rootObject.value("nodes");

    // nodes 必须是数组
    if (!nodesValue.isArray()) {
        qWarning() << "错误：分院剧情 JSON 缺少有效的 nodes 数组。";

        return QStringLiteral("数据加载失败：缺少剧情节点。");
    }

    const QJsonArray nodes = nodesValue.toArray();

    if (nodes.isEmpty()) {
        qWarning() << "错误：分院剧情 nodes 数组为空。";

        return QStringLiteral("数据加载失败：剧情节点为空。");
    }

    // ================= 查找 sorting_start 节点 =================

    for (const QJsonValue &nodeValue : nodes) {
        if (!nodeValue.isObject()) {
            qWarning() << "警告：发现无效的剧情节点，已跳过。";
            continue;
        }

        const QJsonObject nodeObject = nodeValue.toObject();

        const QJsonValue idValue = nodeObject.value("id");

        if (!idValue.isString()) {
            qWarning() << "警告：剧情节点缺少有效的 id 字段，已跳过。";
            continue;
        }

        if (idValue.toString() != QStringLiteral("sorting_start")) {
            continue;
        }

        QString storyText;

        // 优先读取 lines 数组
        const QJsonValue linesValue = nodeObject.value("lines");

        if (linesValue.isArray()) {
            const QJsonArray linesArray = linesValue.toArray();

            for (const QJsonValue &lineValue : linesArray) {
                if (!lineValue.isString()) {
                    qWarning() << "警告：sorting_start 的 lines 中存在非字符串内容，已跳过。";
                    continue;
                }

                const QString line = lineValue.toString().trimmed();

                if (!line.isEmpty()) {
                    if (!storyText.isEmpty()) {
                        storyText += "\n";
                    }

                    storyText += line;
                }
            }
        }

        // 兼容 text 字符串字段
        if (storyText.trimmed().isEmpty()) {
            const QJsonValue textValue = nodeObject.value("text");

            if (textValue.isString()) {
                storyText = textValue.toString().trimmed();
            }
        }

        storyText = storyText.trimmed();

        if (storyText.isEmpty()) {
            qWarning() << "错误：sorting_start 节点缺少有效的 lines 或 text 内容。";

            return QStringLiteral("数据加载失败：分院剧情文本为空。");
        }

        return storyText;
    }

    qWarning() << "错误：没有找到 id 为 sorting_start 的剧情节点。";

    return QStringLiteral("数据加载失败：没有找到分院剧情。");
}

// ================= 点击继续 =================

void SortingHatPage::onContinueClicked()
{
    // 防止剧情数据加载失败后仍然进入答题页面
    if (!m_storyLoaded) {
        qWarning() << "错误：分院剧情数据尚未成功加载，不能继续。";
        return;
    }

    // 发送信号，由主窗口负责切换到分院答题页面
    emit introFinished();
}

// ================= 拦截窗口关闭 =================

void SortingHatPage::closeEvent(QCloseEvent *event)
{
    event->ignore();

    emit requestClose();
}