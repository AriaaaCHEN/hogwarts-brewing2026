#include "storypage.h"
#include <QFont>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

StoryPage::StoryPage(QWidget *parent) : QWidget(parent) {
    this->setStyleSheet("background-color: #F5EBD2;");
    
    m_speakerLabel = new QLabel(this);
    m_speakerLabel->setGeometry(150, 380, 300, 50);
    QFont speakerFont("Microsoft YaHei", 24, QFont::Bold);
    m_speakerLabel->setFont(speakerFont);
    m_speakerLabel->setStyleSheet("color: #1B4D3E;");

    m_textLabel = new QLabel(this);
    m_textLabel->setGeometry(150, 440, 980, 150);
    QFont textFont("Microsoft YaHei", 20);
    m_textLabel->setFont(textFont);
    m_textLabel->setStyleSheet("color: #333333; line-height: 1.5;");
    m_textLabel->setWordWrap(true);
    m_textLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    m_continueBtn = new QPushButton("继续 →", this);
    m_continueBtn->setGeometry(1000, 620, 180, 60);
    QFont btnFont("Microsoft YaHei", 18, QFont::Bold);
    m_continueBtn->setFont(btnFont);
    m_continueBtn->setStyleSheet(
        "QPushButton { background-color: #1B4D3E; color: white; border-radius: 10px; }"
        "QPushButton:hover { background-color: #2A623D; }"
    );
    m_continueBtn->setCursor(Qt::PointingHandCursor);
    
    // 连接按钮：点击时不是直接发信号，而是先播放下一句
    connect(m_continueBtn, &QPushButton::clicked, this, [this]() {
        m_currentLineIndex++;
        if (m_currentLineIndex < m_currentLines.size()) {
            // 还没播完，显示下一句
            m_textLabel->setText(m_currentLines[m_currentLineIndex]);
        } else {
            // 句子播完了，发出信号，让主窗口切页
            emit continueClicked();
        }
    });
}

void StoryPage::setNode(const QString& nodeId) {
    this->setProperty("currentNode", nodeId); // 记住当前节点
    m_currentNodeId = nodeId;
    m_currentLines.clear();
    m_currentLineIndex = 0;

    QFile file(":/assets/data/story.json");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "无法打开 story.json 加载剧情！";
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    
    QJsonArray nodes = doc.object().value("nodes").toArray();
    for (const QJsonValue &nodeVal : nodes) {
        QJsonObject nodeObj = nodeVal.toObject();
        if (nodeObj.value("id").toString() == nodeId) {
            m_speakerLabel->setText(nodeObj.value("speaker").toString());
            
            QJsonArray lines = nodeObj.value("lines").toArray();
            for (const QJsonValue &line : lines) {
                m_currentLines.append(line.toString());
            }

            if (!m_currentLines.isEmpty()) {
                m_textLabel->setText(m_currentLines[0]); // 显示第一句
            }
            return;
        }
    }

    qWarning() << "没有找到剧情节点:" << nodeId;
    m_speakerLabel->setText("旁白");
    m_textLabel->setText("【剧情节点加载失败：" + nodeId + "】");
}