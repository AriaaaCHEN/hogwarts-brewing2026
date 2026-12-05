#include "storypage.h"
#include <QFont>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QPainter>
#include <QPixmap>

// ================= 自定义背景绘制类 =================
class StoryBackground : public QWidget {
public:
    explicit StoryBackground(QWidget *parent = nullptr) : QWidget(parent) {
        // 默认背景
        setBg(":/assets/images/backgrounds/bg_sorting_hat_dialog.png");
    }
    
    void setBg(const QString& path) {
        if (currentPath == path) return;
        currentPath = path;
        bg.load(path);
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        if (bg.isNull()) {
            painter.fillRect(rect(), QColor("#F5EBD2"));
            return;
        }
        QPixmap scaled = bg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        int x = (scaled.width() - width()) / 2;
        int y = (scaled.height() - height()) / 2;
        painter.drawPixmap(rect(), scaled, QRect(x, y, width(), height()));
    }
private:
    QPixmap bg;
    QString currentPath;
};

// ================= StoryPage =================

StoryPage::StoryPage(QWidget *parent) : QWidget(parent) {
    // 1. 全屏背景图
    m_bgWidget = new StoryBackground(this);
    m_bgWidget->setGeometry(0, 0, 1280, 720);
    m_bgWidget->lower();

    // 2. 说话人标签
    m_speakerLabel = new QLabel(this);
    m_speakerLabel->setGeometry(340, 330, 600, 40);
    QFont speakerFont("Microsoft YaHei", 22, QFont::Bold);
    m_speakerLabel->setFont(speakerFont);
    m_speakerLabel->setStyleSheet("color: transparent; background: transparent;"); // 隐藏，因为背景图自带了
    m_speakerLabel->setAlignment(Qt::AlignCenter);

    // 3. 剧情文本标签
    m_textLabel = new QLabel(this);
    m_textLabel->setGeometry(340, 450, 600, 200); // 使用你调好的坐标
    QFont textFont("Microsoft YaHei", 20);
    m_textLabel->setFont(textFont);
    m_textLabel->setStyleSheet("color: #3B2B1F; background: transparent; line-height: 1.5;");
    m_textLabel->setWordWrap(true);
    m_textLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    // 4. 继续按钮
    m_continueBtn = new QPushButton("继续 →", this);
    m_continueBtn->setGeometry(530, 615, 230, 65); // 使用你调好的坐标
    QFont btnFont("Microsoft YaHei", 18, QFont::Bold);
    m_continueBtn->setFont(btnFont);
    m_continueBtn->setStyleSheet(
        "QPushButton { background-color: transparent; color: #5A3A1B; border: none; }"
        "QPushButton:hover { color: #D4AF37; background-color: rgba(255, 215, 0, 30); border-radius: 8px; }"
        "QPushButton:pressed { color: #F5EBD2; }"
    );
    m_continueBtn->setCursor(Qt::PointingHandCursor);
    
    // 逐句播放逻辑（完全保留你的）
    connect(m_continueBtn, &QPushButton::clicked, this, [this]() {
        m_currentLineIndex++;
        if (m_currentLineIndex < m_currentLines.size()) {
            m_textLabel->setText(m_currentLines[m_currentLineIndex]);
        } else {
            emit continueClicked();
        }
    });
}

void StoryPage::setNode(const QString& nodeId) {
    this->setProperty("currentNode", nodeId); 
    m_currentNodeId = nodeId;
    m_currentLines.clear();
    m_currentLineIndex = 0;

    // 每进一个节点先恢复默认对齐，避免上一个节点留下的排版影响当前节点。
    m_textLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    // 👇 动态切换背景图 + 对应排版
    // 这五句统一用学期末的羊皮纸背景。该背景中央是一整块空白羊皮纸，
    // 台词和「继续」按钮都要收进羊皮纸范围内，不能沿用分院帽底图的坐标。
    const bool isSemesterEndingScene =
        nodeId == "hermione_meet_1"
        || nodeId == "hermione_meet_3"
        || nodeId == "ending_1"
        || nodeId == "ending_3"
        || nodeId == "ending_credit";

    // 其余赫敏场景（hermione_meet_2/4）继续用左上角自带气泡的插画。
    const bool isHermioneScene =
        nodeId.startsWith("hermione_meet")
        && nodeId != "hermione_meet_1"
        && nodeId != "hermione_meet_3";

    if (isSemesterEndingScene) {
        m_bgWidget->setBg(":/assets/images/backgrounds/bg_semester_ending.png");

        m_textLabel->setGeometry(330, 260, 620, 160);
        m_textLabel->setFont(QFont("Microsoft YaHei", 20));
        m_textLabel->setStyleSheet("color: #3B2B1F; background: transparent; line-height: 1.5;");
        m_textLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        m_continueBtn->setGeometry(535, 430, 210, 55);
        m_continueBtn->setText("继续 →");
        m_continueBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
        m_continueBtn->setStyleSheet(
            "QPushButton { background-color: transparent; color: #5A3A1B; border: none; }"
            "QPushButton:hover { color: #D4AF37; background-color: rgba(255, 215, 0, 30); border-radius: 8px; }"
            "QPushButton:pressed { color: #F5EBD2; }"
            );
    }
    else if (isHermioneScene) {
        // 第三段剧情（进阶魔药之前）：赫敏的场景插画。
        // 这张图左上角自带羊皮纸气泡，台词要放进气泡里，继续按钮放在气泡下方。
        m_bgWidget->setBg(":/assets/images/backgrounds/bg_story_scene_01.png");

        m_textLabel->setGeometry(95, 152, 390, 135);
        m_textLabel->setFont(QFont("Microsoft YaHei", 16));
        m_textLabel->setStyleSheet("color: #3B2B1F; background: transparent;");

        m_continueBtn->setGeometry(530, 648, 220, 52);
        m_continueBtn->setText("继续");
        m_continueBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
        m_continueBtn->setStyleSheet(
            "QPushButton { background-color: transparent; color: #F0E0BA; border: none; }"
            "QPushButton:hover { color: #FFE9A8; background-color: rgba(255, 215, 0, 20); border-radius: 10px; }"
            "QPushButton:pressed { color: #D8C08A; }"
            );
    }
    else {
        // 恢复默认排版（分院帽 / 海格等场景共用）
        m_textLabel->setGeometry(340, 450, 600, 200);
        m_textLabel->setFont(QFont("Microsoft YaHei", 20));
        m_textLabel->setStyleSheet("color: #3B2B1F; background: transparent; line-height: 1.5;");

        m_continueBtn->setGeometry(530, 615, 230, 65);
        m_continueBtn->setText("继续 →");
        m_continueBtn->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
        m_continueBtn->setStyleSheet(
            "QPushButton { background-color: transparent; color: #5A3A1B; border: none; }"
            "QPushButton:hover { color: #D4AF37; background-color: rgba(255, 215, 0, 30); border-radius: 8px; }"
            "QPushButton:pressed { color: #F5EBD2; }"
            );

        if (nodeId.startsWith("hagrid_")
            || nodeId.startsWith("task1_")
            || nodeId.startsWith("fail_task1")
            || nodeId.startsWith("task2_open")
            || nodeId.startsWith("ending_")) {
            // 海格的剧情，用海格的专属背景（task2_open「手好多了」、结尾几段也发生在海格这里）
            m_bgWidget->setBg(":/assets/images/backgrounds/bg_sorting_wizard_dialog.png");
        }
        else {
            // 默认（比如分院帽、旁白等）用默认卷轴
            m_bgWidget->setBg(":/assets/images/backgrounds/bg_sorting_hat_dialog.png");
        }
    }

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
                m_textLabel->setText(m_currentLines[0]); 
            }
            return;
        }
    }

    qWarning() << "没有找到剧情节点:" << nodeId;
    m_speakerLabel->setText("旁白");
    m_textLabel->setText("【剧情节点加载失败：" + nodeId + "】");
}