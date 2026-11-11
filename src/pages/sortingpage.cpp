#include "sortingpage.h"
#include "../gamedata.h"

#include <QFont>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QDebug>
#include <QCloseEvent>
#include <cmath>
#include <limits>
#include <QPainter>
#include <QPixmap>
#include <QLabel>
#include <QPushButton>

// ================= 自定义背景绘制类 =================
class SortingQuizBackground : public QWidget {
public:
    explicit SortingQuizBackground(QWidget *parent = nullptr) : QWidget(parent) {
        // 加载答题图和结果图
        quizBg.load(":/assets/images/backgrounds/bg_sorting_quiz.png");
        resultBg.load(":/assets/images/backgrounds/bg_sorting_result.png");
    }
    
    // 切换背景图（答题/结果）
    void setResultMode(bool isResult) {
        m_isResult = isResult;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        QPixmap currentBg = m_isResult ? resultBg : quizBg;
        
        if (currentBg.isNull()) {
            painter.fillRect(rect(), QColor("#F5EBD2"));
            return;
        }
        QPixmap scaled = currentBg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        int x = (scaled.width() - width()) / 2;
        int y = (scaled.height() - height()) / 2;
        painter.drawPixmap(rect(), scaled, QRect(x, y, width(), height()));
    }
private:
    QPixmap quizBg;
    QPixmap resultBg;
    bool m_isResult = false;
};

// ================= 构造函数 =================

SortingPage::SortingPage(QWidget *parent)
    : QWidget(parent)
{
    // 1. 背景
    SortingQuizBackground *bgWidget = new SortingQuizBackground(this);
    bgWidget->setGeometry(0, 0, 1280, 720);
    bgWidget->lower();
    m_bgWidget = bgWidget; 

    // ================= 答题区域 =================
    m_quizWidget = new QWidget(this);
    m_quizWidget->setGeometry(0, 0, 1280, 720);
    m_quizWidget->setStyleSheet("background: transparent;");

    // 题目文字（用你调好的坐标）
    m_questionLabel = new QLabel("题目加载中...", m_quizWidget);
    m_questionLabel->setGeometry(340, 242, 600, 80);
    QFont qFont("Microsoft YaHei", 22, QFont::Bold);
    m_questionLabel->setFont(qFont);
    m_questionLabel->setStyleSheet("color: #3B2B1F; background: transparent;");
    m_questionLabel->setAlignment(Qt::AlignCenter);
    m_questionLabel->setWordWrap(true);

    // 选项容器（用你调好的坐标）
    m_optionsWidget = new QWidget(m_quizWidget);
    m_optionsWidget->setGeometry(320, 342, 600, 300); 
    m_optionsWidget->setStyleSheet("background: transparent;");

    // ================= 结果区域 =================
    m_resultWidget = new QWidget(this);
    m_resultWidget->setGeometry(0, 0, 1280, 720);
    m_resultWidget->setStyleSheet("background: transparent;");
    m_resultWidget->hide();

    // 因为新结果图里已经画好所有文字了，所以隐藏这个标签
    m_resultLabel = new QLabel("", m_resultWidget);
    m_resultLabel->hide(); 

    // ================= 学院选择按钮 (隐形盖在院徽上) =================
    QStringList houseIds = {"gryffindor", "slytherin", "ravenclaw", "hufflepuff"};

    for (int i = 0; i < 4; ++i) {
        QPushButton *btn = new QPushButton(m_resultWidget);
        // 坐标微调：x 从 170 开始，每个宽 180，间隔 60
        btn->setGeometry(170 + i * 240, 450, 180, 180);
        
        // 完全透明，悬停发光
        btn->setStyleSheet(
            "QPushButton {"
            "  background-color: transparent;"
            "  border: none;"
            "  border-radius: 90px;"
            "}"
            "QPushButton:hover {"
            "  background-color: rgba(255, 255, 255, 40);"
            "  border: 3px solid #FFD700;"
            "}"
        );
        btn->setCursor(Qt::PointingHandCursor);
        
        QString hId = houseIds[i];
        connect(btn, &QPushButton::clicked, this, [this, hId]() { onHouseClicked(hId); });
    }

    loadQuizFromJson();
    showQuestion(0);
}

// ================= 从 JSON 加载题目 =================
void SortingPage::loadQuizFromJson()
{
    m_questions.clear();
    m_dataValid = false;

    QFile file(":/assets/data/story.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;

    const QByteArray jsonData = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) return;

    QJsonArray quizArray = doc.object().value("sorting_quiz").toArray();
    for (int i = 0; i < quizArray.size(); ++i) {
        QJsonObject qObj = quizArray.at(i).toObject();
        QString qText = qObj.value("question").toString();
        if (qText.isEmpty()) continue;

        QuizQuestion question;
        question.text = qText;

        QJsonArray optionsArray = qObj.value("options").toArray();
        for (int j = 0; j < optionsArray.size(); ++j) {
            QJsonObject optObj = optionsArray.at(j).toObject();
            QString optText = optObj.value("text").toString();
            if (optText.isEmpty()) continue;

            QuizOption option;
            option.text = optText;
            option.gScore = optObj.value("gryffindor").toInt(0);
            option.sScore = optObj.value("slytherin").toInt(0);
            option.rScore = optObj.value("ravenclaw").toInt(0);
            option.hScore = optObj.value("hufflepuff").toInt(0);
            question.options.append(option);
        }
        if (!question.options.isEmpty()) m_questions.append(question);
    }
    if (!m_questions.isEmpty()) m_dataValid = true;
}

// ================= 清理旧选项按钮 =================
void SortingPage::clearOptionButtons()
{
    for (QPushButton *btn : m_optionButtons) {
        if (btn) delete btn;
    }
    m_optionButtons.clear();
}

// ================= 显示题目 =================
void SortingPage::showQuestion(int idx)
{
    m_resultWidget->hide();
    m_quizWidget->show();
    if (m_bgWidget) m_bgWidget->setResultMode(false); // 切回答题图

    if (!m_dataValid || m_questions.isEmpty()) {
        m_questionLabel->setText("数据加载失败");
        clearOptionButtons();
        m_optionsWidget->hide();
        return;
    }
    if (idx >= m_questions.size()) {
        showResult();
        return;
    }

    m_current = idx;
    const QuizQuestion &question = m_questions.at(idx);
    m_questionLabel->setText(question.text);

    clearOptionButtons();
    m_optionsWidget->show();
    m_optionsWidget->raise();

    // 宽度加宽，字号变小，防止溢出
    const int buttonWidth = 660;
    const int buttonHeight = 54;
    const int spacing = 16;
    
    const int optionCount = question.options.size();
    const int totalHeight = optionCount * buttonHeight + (optionCount - 1) * spacing;
    int startY = (m_optionsWidget->height() - totalHeight) / 2;
    if (startY < 0) startY = 0;

    for (int i = 0; i < optionCount; ++i) {
        const QuizOption &option = question.options.at(i);
        QPushButton *btn = new QPushButton(option.text, m_optionsWidget);
        btn->setGeometry(0, startY + i * (buttonHeight + spacing), buttonWidth, buttonHeight);
        
        btn->setStyleSheet(
            "QPushButton { "
            "  font-size: 16px; "
            "  font-weight: bold; "
            "  background-color: transparent; "
            "  color: #3B2B1F; "
            "  border: none; "
            "  padding: 0px;"
            "}"
            "QPushButton:hover { background-color: rgba(255, 215, 0, 40); border-radius: 8px; }"
            "QPushButton:pressed { background-color: rgba(255, 215, 0, 80); }"
            );
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, i]() { onOptionClicked(i); });
        m_optionButtons.append(btn);
        btn->show();
    }
}

// ================= 点击选项 =================
void SortingPage::onOptionClicked(int optionIdx)
{
    if (!m_dataValid) return;
    if (m_current < 0 || m_current >= m_questions.size()) return;

    const QuizQuestion &question = m_questions.at(m_current);
    if (optionIdx < 0 || optionIdx >= question.options.size()) return;

    const QuizOption &option = question.options.at(optionIdx);
    m_scoreG += option.gScore;
    m_scoreS += option.sScore;
    m_scoreR += option.rScore;
    m_scoreH += option.hScore;

    showQuestion(m_current + 1);
}

// ================= 显示结果 =================
void SortingPage::showResult()
{
    if (!m_dataValid || m_questions.isEmpty()) return;

    m_quizWidget->hide();
    m_resultWidget->show();
    if (m_bgWidget) m_bgWidget->setResultMode(true); // 切到结果图
}

// ================= 选择学院 =================
void SortingPage::onHouseClicked(const QString& house)
{
    emit finished(house);
}

// ================= 重置答题 =================
void SortingPage::resetQuiz()
{
    m_current = 0;
    m_scoreG = 0;
    m_scoreS = 0;
    m_scoreR = 0;
    m_scoreH = 0;
    m_quizWidget->show();
    m_resultWidget->hide();
    if (m_bgWidget) m_bgWidget->setResultMode(false);
    showQuestion(0);
}

// ================= 拦截窗口关闭 =================
void SortingPage::closeEvent(QCloseEvent *event)
{
    event->ignore();
    emit requestClose();
}