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
    textLabel->setText(loadStoryText());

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

    // 文字区域宽度为页面宽度的 80%
    const int labelW = qMax(1, qRound(1280 * 0.8));

    // 文字区域高度固定为 250 像素
    const int labelH = 250;

    // 水平居中
    const int labelX = (1280 - labelW) / 2;

    // 垂直放在屏幕中下方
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

    // 水平居中
    const int buttonX = (1280 - buttonW) / 2;

    // 默认位于文字下方，间距 30 像素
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
    // 从 Qt 资源系统读取文件，而不是读取工作目录中的相对路径
    const QString filePath =
        QStringLiteral(":/assets/data/story.json");

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "无法打开分院剧情资源：" << filePath;
        qWarning() << "请检查 .qrc 文件是否包含 story.json。";

        return QStringLiteral("剧情加载失败，请检查游戏资源文件。");
    }

    const QByteArray jsonData = file.readAll();
    file.close();

    // 解析 JSON
    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "分院剧情 JSON 解析失败："
                   << parseError.errorString();

        return QStringLiteral("剧情加载失败，请检查 JSON 格式。");
    }

    // 根节点必须是对象
    if (!document.isObject()) {
        qWarning() << "分院剧情 JSON 的根节点不是对象。";

        return QStringLiteral("剧情加载失败，JSON 数据结构不正确。");
    }

    const QJsonObject rootObject = document.object();
    const QJsonValue nodesValue = rootObject.value("nodes");

    // nodes 必须是数组
    if (!nodesValue.isArray()) {
        qWarning() << "分院剧情 JSON 缺少有效的 nodes 数组。";

        return QStringLiteral("剧情加载失败，缺少剧情节点。");
    }

    const QJsonArray nodes = nodesValue.toArray();

    // 查找 sorting_start 节点
    for (const QJsonValue &nodeValue : nodes) {
        if (!nodeValue.isObject()) {
            continue;
        }

        const QJsonObject nodeObject = nodeValue.toObject();

        if (nodeObject.value("id").toString()
            != QStringLiteral("sorting_start")) {
            continue;
        }

        // 【关键修复】D 的 JSON 用的是 lines 数组，而不是 text 字符串
        QJsonValue linesValue = nodeObject.value("lines");
        QString storyText = "";

        if (linesValue.isArray()) {
            QJsonArray linesArray = linesValue.toArray();
            for (const QJsonValue &lineVal : linesArray) {
                storyText += lineVal.toString() + "\n";
            }
        } else {
            // 如果以后 D 改成了 text，这里也能兼容
            storyText = nodeObject.value("text").toString();
        }

        storyText = storyText.trimmed();

        if (storyText.isEmpty()) {
            qWarning() << "sorting_start 节点的剧情文本为空。";
            return QStringLiteral("剧情加载失败，剧情文本为空。");
        }

        return storyText;
    }

    qWarning() << "没有找到 id 为 sorting_start 的剧情节点。";

    return QStringLiteral("剧情加载失败，没有找到分院剧情。");
}

// ================= 点击继续 =================

void SortingHatPage::onContinueClicked()
{
    // 发送信号，由主窗口负责切换到分院答题页面
    emit introFinished();
}