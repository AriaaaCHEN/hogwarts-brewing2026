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
#include <QDialog>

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
        btn->setGeometry(230 + i * 210, 450, 180, 180);
        
        // 完全透明，悬停发光
        btn->setStyleSheet(
            "QPushButton {"
            "  background-color: transparent;"
            "  border: none;"
            "  border-radius: 90px;"
            "}"
            "QPushButton:hover {"
            "  background-color: rgba(255, 255, 255, 40);" // 只保留淡淡的白光
            "  border-radius: 90px;"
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

    // 【P2-4】按钮宽度与父控件保持一致，避免 660 > 600 导致的溢出
    const int buttonWidth = m_optionsWidget->width();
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
// ================= 显示分院结果 =================

void SortingPage::showResult()
{
    if (!m_dataValid || m_questions.isEmpty()) return;

    m_quizWidget->hide();
    m_resultWidget->show();
    if (m_bgWidget) m_bgWidget->setResultMode(true);

    // ================= 计算百分比 =================
    qint64 total = m_scoreG + m_scoreS + m_scoreR + m_scoreH;
    if (total <= 0) total = 1;

    int pG = qRound(m_scoreG * 100.0 / total);
    int pS = qRound(m_scoreS * 100.0 / total);
    int pR = qRound(m_scoreR * 100.0 / total);
    int pH = qRound(m_scoreH * 100.0 / total);

    // ================= 找最高学院 =================
    QString topHouseName = "格兰芬多";
    qint64 maxScore = m_scoreG;
    if (m_scoreS > maxScore) { maxScore = m_scoreS; topHouseName = "斯莱特林"; }
    if (m_scoreR > maxScore) { maxScore = m_scoreR; topHouseName = "拉文克劳"; }
    if (m_scoreH > maxScore) { maxScore = m_scoreH; topHouseName = "赫奇帕奇"; }

    // ================= 拼接全部文字 =================
    // 根据 C 给的图，第一行是四个学院的百分比，第二行是帽子的话
    QString resultText = QString(
        "格兰芬多：%1%   斯莱特林：%2%   拉文克劳：%3%   赫奇帕奇：%4%\n\n"
        "帽子说：你的心里 %5 占了最大一块，\n"
        "但帽子最看重的，永远是你自己的选择。"
    ).arg(pG).arg(pS).arg(pR).arg(pH).arg(topHouseName);

    // 👇 取消隐藏，并设置文字样式
    m_resultLabel->show();
    
    // 👇 这里的坐标需要根据真实图片微调
    // 因为要把这一大段文字放在图中间的羊皮纸上，所以需要拉宽拉高
    m_resultLabel->setGeometry(240, 250, 800, 200); 
    
    // 设置字体和颜色（深棕色加粗）
    m_resultLabel->setStyleSheet(
        "color: #3B2B1F;"
        "background: transparent;"
        "font-size: 20px;"
        "font-weight: bold;"
        "line-height: 1.5;" // 增加行距，更好看
    );
    
    m_resultLabel->setAlignment(Qt::AlignCenter); // 居中对齐
    m_resultLabel->setText(resultText);
}

// ================= 选择学院 =================
void SortingPage::onHouseClicked(const QString& house)
{
    // 根据玩家选的学院，生成分院帽的劝说台词
    QString pickText = "";
    if (house == "gryffindor") {
        pickText = "嗯……你很有勇气，适合格兰芬多。\n但我也看到你心里有一点好奇，一点不服输。\n你确定不去斯莱特林？那里也能出大人物的。";
    } else if (house == "slytherin") {
        pickText = "斯莱特林？好眼光，那里能出大人物。\n不过你心里那团火，地窖里可关不住。\n真的不再想想？";
    } else if (house == "ravenclaw") {
        pickText = "拉文克劳？聪明的选择。\n只是你那股热乎劲儿，鹰塔可装不下。\n确定不再想想？";
    } else if (house == "hufflepuff") {
        pickText = "赫奇帕奇？忠诚的人最难得。\n可你眼里的那点野心，獾窝里会憋坏的。\n确定吗？";
    }

    // 自定义确认框：背景使用分院帽的考虑专用羊皮纸图
    QDialog considerDialog(this);
    considerDialog.setWindowTitle("分院帽的考虑");
    considerDialog.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    considerDialog.setFixedSize(880, 440);

    // 背景图按弹窗尺寸缩放，避免只显示图片左上角
    QLabel *bgLabel = new QLabel(&considerDialog);
    bgLabel->setGeometry(0, 0, considerDialog.width(), considerDialog.height());
    QPixmap bgPixmap(":/assets/images/dialogs/dialog_sorting_hat_consideration_bg_v1.png");
    if (!bgPixmap.isNull()) {
        // 按屏幕缩放倍率准备像素，避免高分屏下背景发虚
        const qreal dpr = considerDialog.devicePixelRatioF();
        QPixmap scaledBg = bgPixmap.scaled(
            QSize(qRound(considerDialog.width() * dpr),
                  qRound(considerDialog.height() * dpr)),
            Qt::IgnoreAspectRatio,
            Qt::SmoothTransformation);
        scaledBg.setDevicePixelRatio(dpr);
        bgLabel->setPixmap(scaledBg);
    } else {
        qWarning() << "分院帽确认框背景图加载失败";
        bgLabel->setStyleSheet("background-color: #F5EBD2;");
    }
    bgLabel->lower();

    // 正文放在羊皮纸中上部，避开四周装饰
    QLabel *textLabel = new QLabel(pickText, &considerDialog);
    textLabel->setGeometry(110, 65, 660, 210);
    textLabel->setWordWrap(true);
    textLabel->setAlignment(Qt::AlignCenter);
    textLabel->setFont(QFont("Microsoft YaHei", 19));
    textLabel->setStyleSheet("color: #3B2B1F; background: transparent;");

    // 两个按钮对准背景图右下角预留的绿色按钮凹槽
    const QString buttonStyle =
        "QPushButton {"
        "  background-color: transparent; color: #F5EBD2;"
        "  border: none; font-size: 18px; font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: rgba(255, 215, 0, 35); border-radius: 12px; }"
        "QPushButton:pressed { background-color: rgba(0, 0, 0, 45); border-radius: 12px; }";

    QPushButton *yesBtn = new QPushButton("就选这个！", &considerDialog);
    yesBtn->setGeometry(405, 287, 167, 68);
    yesBtn->setStyleSheet(buttonStyle);
    yesBtn->setCursor(Qt::PointingHandCursor);
    yesBtn->setDefault(true);

    QPushButton *noBtn = new QPushButton("我再想想", &considerDialog);
    noBtn->setGeometry(585, 287, 170, 68);
    noBtn->setStyleSheet(buttonStyle);
    noBtn->setCursor(Qt::PointingHandCursor);

    connect(yesBtn, &QPushButton::clicked, &considerDialog, &QDialog::accept);
    connect(noBtn, &QPushButton::clicked, &considerDialog, &QDialog::reject);

    // 居中到分院页上方
    const QPoint center = mapToGlobal(rect().center());
    considerDialog.move(center - considerDialog.rect().center());
    yesBtn->setFocus();

    if (considerDialog.exec() == QDialog::Accepted) {
        // 玩家确定，发信号切页
        emit finished(house);
    } else {
        // 玩家反悔，什么也不做，停留在当前结果页让他重新选
        qDebug() << "玩家决定再想想，重新选择学院。";
    }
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