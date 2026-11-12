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
#include <QPainter>
#include <QPixmap>

// ================= 自定义背景绘制类 =================
class SortingHatBackground : public QWidget {
public:
    explicit SortingHatBackground(QWidget *parent = nullptr) : QWidget(parent) {
        bg.load(":/assets/images/backgrounds/bg_sorting_hat_dialog.png");
    }
protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        if (bg.isNull()) {
            painter.fillRect(rect(), QColor("#1a1a1a"));
            return;
        }
        // Cover 裁切：等比放大并居中裁切，保证不变形
        QPixmap scaled = bg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        int x = (scaled.width() - width()) / 2;
        int y = (scaled.height() - height()) / 2;
        painter.drawPixmap(rect(), scaled, QRect(x, y, width(), height()));
    }
private:
    QPixmap bg;
};

// ================= 构造函数 =================

SortingHatPage::SortingHatPage(QWidget *parent)
    : QWidget(parent)
{
    // 1. 设置全屏背景图
    SortingHatBackground *bgWidget = new SortingHatBackground(this);
    bgWidget->setGeometry(0, 0, 1280, 720);
    bgWidget->lower(); // 放在最底层

    // ================= 剧情文字 =================

    textLabel = new QLabel(this);

    // 居中对齐，允许换行
    textLabel->setAlignment(Qt::AlignCenter);
    textLabel->setWordWrap(true);
    textLabel->setTextInteractionFlags(Qt::NoTextInteraction);

    QFont storyFont("Microsoft YaHei", 18);
    textLabel->setFont(storyFont);

    // 透明背景，深棕色文字（适配羊皮纸）
    textLabel->setStyleSheet(
        "QLabel {"
        "    background-color: transparent;"
        "    color: #3B2B1F;"
        "    line-height: 1.5;"
        "}"
        );

    // 读取 JSON 中的剧情内容
    const QString storyText = loadStoryText();
    textLabel->setText(storyText);

    // 判断剧情是否加载成功
    m_storyLoaded = !storyText.startsWith(QStringLiteral("数据加载失败"));

    // ================= 继续按钮 =================

    continueBtn = new QPushButton("戴上分院帽", this);
    // 字体变大（从 14 变成 20）并且加粗
    continueBtn->setFont(QFont("Microsoft YaHei", 20, QFont::Bold));

    // 样式：完全透明，文字古铜色，悬停时泛起金光
    continueBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: transparent;" // 完全透明
        "    color: #5A3A1B;"               // 原本羊皮纸上的深棕色文字
        "    border: none;"                  // 去掉边框
        "}"
        "QPushButton:hover {"
        "    color: #D4AF37;"               // 鼠标悬停时，文字变成亮金色
        "    background-color: rgba(255, 215, 0, 30);" // 微微的金光背景
        "    border-radius: 8px;"
        "}"
        "QPushButton:pressed {"
        "    color: #F5EBD2;"               // 按下时变成羊皮纸白
        "}"
        );
    // 剧情加载失败时，不允许继续
    continueBtn->setEnabled(m_storyLoaded);

    connect(continueBtn, &QPushButton::clicked, this, &SortingHatPage::onContinueClicked);

    // ================= 手动固定布局 =================
    // 因为背景图是固定的，我们直接用绝对坐标把文字和按钮塞进羊皮纸框里
    // 羊皮纸框大致位于屏幕中间偏下
    
    textLabel->setGeometry(340, 380, 600, 200); // 文字区域
    continueBtn->setGeometry(530, 615, 230, 65); // 按钮放在羊皮纸右下角
}

// ================= 读取 JSON 剧情（保留 B 的完美校验逻辑） =================

QString SortingHatPage::loadStoryText() const
{
    const QString filePath = QStringLiteral(":/assets/data/story.json");
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "错误：无法打开分院剧情资源：" << filePath;
        return QStringLiteral("数据加载失败：无法读取分院剧情资源。");
    }

    const QByteArray jsonData = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "错误：分院剧情 JSON 解析失败：" << parseError.errorString();
        return QStringLiteral("数据加载失败：分院剧情 JSON 格式错误。");
    }

    if (!document.isObject()) {
        qWarning() << "错误：分院剧情 JSON 的根节点不是对象。";
        return QStringLiteral("数据加载失败：剧情 JSON 数据结构不正确。");
    }

    const QJsonObject rootObject = document.object();
    const QJsonValue nodesValue = rootObject.value("nodes");

    if (!nodesValue.isArray()) {
        qWarning() << "错误：分院剧情 JSON 缺少有效的 nodes 数组。";
        return QStringLiteral("数据加载失败：缺少剧情节点。");
    }

    const QJsonArray nodes = nodesValue.toArray();
    if (nodes.isEmpty()) {
        qWarning() << "错误：分院剧情 nodes 数组为空。";
        return QStringLiteral("数据加载失败：剧情节点为空。");
    }

    for (const QJsonValue &nodeValue : nodes) {
        if (!nodeValue.isObject()) continue;

        const QJsonObject nodeObject = nodeValue.toObject();
        const QJsonValue idValue = nodeObject.value("id");

        if (!idValue.isString() || idValue.toString() != QStringLiteral("sorting_start")) {
            continue;
        }

        QString storyText;
        const QJsonValue linesValue = nodeObject.value("lines");

        if (linesValue.isArray()) {
            const QJsonArray linesArray = linesValue.toArray();
            for (const QJsonValue &lineValue : linesArray) {
                if (!lineValue.isString()) continue;
                const QString line = lineValue.toString().trimmed();
                if (!line.isEmpty()) {
                    if (!storyText.isEmpty()) storyText += "\n";
                    storyText += line;
                }
            }
        }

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
    if (!m_storyLoaded) {
        qWarning() << "错误：分院剧情数据尚未成功加载，不能继续。";
        return;
    }
    emit introFinished();
}