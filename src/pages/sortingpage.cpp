#include "sortingpage.h"
#include "../gamedata.h"
#include <QFont>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

SortingPage::SortingPage(QWidget *parent) : QWidget(parent) {
    this->setStyleSheet("background-color: #F5EBD2;");

    QLabel *title = new QLabel("分院仪式", this);
    title->setGeometry(540, 50, 200, 60);
    QFont titleFont("Microsoft YaHei", 28, QFont::Bold);
    title->setFont(titleFont);
    title->setStyleSheet("color: #1B4D3E;");
    title->setAlignment(Qt::AlignCenter);

    m_quizWidget = new QWidget(this);
    m_quizWidget->setGeometry(0, 120, 1280, 600);

    m_questionLabel = new QLabel("题目加载中...", m_quizWidget);
    m_questionLabel->setGeometry(100, 50, 1080, 80);
    QFont qFont("Microsoft YaHei", 22, QFont::Bold);
    m_questionLabel->setFont(qFont);
    m_questionLabel->setStyleSheet("color: #333;");
    m_questionLabel->setAlignment(Qt::AlignCenter);
    m_questionLabel->setWordWrap(true);

    m_optionsLayout = new QVBoxLayout();
    QWidget *optionsWidget = new QWidget(m_quizWidget);
    optionsWidget->setGeometry(240, 150, 800, 400);
    optionsWidget->setLayout(m_optionsLayout);
    m_optionsLayout->setSpacing(20);
    m_optionsLayout->setAlignment(Qt::AlignTop);

    m_resultWidget = new QWidget(this);
    m_resultWidget->setGeometry(0, 120, 1280, 600);
    m_resultWidget->hide();

    m_resultLabel = new QLabel("分院帽正在思考...", m_resultWidget);
    m_resultLabel->setGeometry(100, 20, 1080, 250);
    m_resultLabel->setFont(qFont);
    m_resultLabel->setStyleSheet("color: #1B4D3E;");
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setWordWrap(true);

    QFont houseFont("Microsoft YaHei", 18, QFont::Bold);
    QStringList houseNames = {"格兰芬多", "斯莱特林", "拉文克劳", "赫奇帕奇"};
    QStringList houseIds = {"gryffindor", "slytherin", "ravenclaw", "hufflepuff"};
    QStringList colors = {"#AE0001", "#2A623D", "#222F5B", "#ECB939"};

    for (int i = 0; i < 4; ++i) {
        QPushButton *btn = new QPushButton(houseNames[i], m_resultWidget);
        btn->setGeometry(160 + i * 240, 300, 180, 180);
        btn->setFont(houseFont);
        btn->setStyleSheet(QString(
                               "QPushButton { background-color: %1; color: white; "
                               "border: 2px solid transparent; border-radius: 80px; }"
                               "QPushButton:hover { border: 4px solid #D4AF37; }"
                               "QPushButton:pressed { background-color: rgba(0, 0, 0, 0.2); "
                               "border: 4px solid #F5EBD2; }"
                               ).arg(colors[i]));
        QString hId = houseIds[i];
        connect(btn, &QPushButton::clicked, this, [this, hId]() { onHouseClicked(hId); });
    }

    loadQuizFromJson(); // 启动时加载
    showQuestion(0);
}

// 👇 核心：从 D 的 story.json 读取题目
void SortingPage::loadQuizFromJson() {
    m_questions.clear();
    QFile file(":/assets/data/story.json");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "无法打开 story.json 加载分院测试！";
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    QJsonArray quizArray = doc.object().value("sorting_quiz").toArray();
    for (const QJsonValue &qVal : quizArray) {
        QJsonObject qObj = qVal.toObject();
        QuizQuestion q;
        q.text = qObj.value("question").toString();

        QJsonArray optArray = qObj.value("options").toArray();
        for (const QJsonValue &oVal : optArray) {
            QJsonObject oObj = oVal.toObject();
            QuizOption opt;
            opt.text = oObj.value("text").toString();
            opt.gScore = oObj.value("gryffindor").toInt();
            opt.sScore = oObj.value("slytherin").toInt();
            opt.rScore = oObj.value("ravenclaw").toInt();
            opt.hScore = oObj.value("hufflepuff").toInt();
            q.options.append(opt);
        }
        m_questions.append(q);
    }
    qDebug() << "成功从 JSON 加载了" << m_questions.size() << "道分院测试题！";
}

void SortingPage::clearLayout(QLayout *layout) {
    if (!layout) return;
    QLayoutItem *item;
    while ((item = layout->takeAt(0)) != nullptr) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

void SortingPage::showQuestion(int idx) {
    if (idx >= m_questions.size()) {
        showResult();
        return;
    }

    m_current = idx;
    const QuizQuestion &q = m_questions[idx];
    m_questionLabel->setText(q.text);

    clearLayout(m_optionsLayout);

    for (int i = 0; i < q.options.size(); ++i) {
        QPushButton *btn = new QPushButton(q.options[i].text, this);
        btn->setFixedSize(600, 60);
        btn->setStyleSheet(
            "QPushButton { font-size: 18px; background-color: white; color: #333; "
            "border: 1px solid #1B4D3E; border-radius: 5px; }"
            "QPushButton:hover { background-color: #E8F5E9; "
            "border: 2px solid #1B4D3E; }"
            "QPushButton:pressed { background-color: #A5D6A7; "
            "border: 2px solid #1B4D3E; color: #000; }"
            );
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, i]() { onOptionClicked(i); });
        m_optionsLayout->addWidget(btn, 0, Qt::AlignCenter);
    }
}

void SortingPage::onOptionClicked(int optionIdx) {
    const QuizQuestion &q = m_questions[m_current];
    if (optionIdx < q.options.size()) {
        m_scoreG += q.options[optionIdx].gScore;
        m_scoreS += q.options[optionIdx].sScore;
        m_scoreR += q.options[optionIdx].rScore;
        m_scoreH += q.options[optionIdx].hScore;
    }
    showQuestion(m_current + 1);
}

void SortingPage::showResult() {
    m_quizWidget->hide();
    m_resultWidget->show();

    int total = m_scoreG + m_scoreS + m_scoreR + m_scoreH;
    if (total == 0) total = 1;

    int pG = (m_scoreG * 100) / total;
    int pS = (m_scoreS * 100) / total;
    int pR = (m_scoreR * 100) / total;
    int pH = (m_scoreH * 100) / total;

    QString topHouseName = "格兰芬多";
    int maxScore = m_scoreG;
    if (m_scoreS > maxScore) { maxScore = m_scoreS; topHouseName = "斯莱特林"; }
    if (m_scoreR > maxScore) { maxScore = m_scoreR; topHouseName = "拉文克劳"; }
    if (m_scoreH > maxScore) { maxScore = m_scoreH; topHouseName = "赫奇帕奇"; }

    QString resultText = QString(
                             "测试完成！\n\n"
                             "格兰芬多：%1%   斯莱特林：%2%\n"
                             "拉文克劳：%3%   赫奇帕奇：%4%\n\n"
                             "帽子说：你的心里 %5 占了最大一块，\n"
                             "但帽子最看重的，永远是你自己的选择。\n"
                             "请点选你心仪的学院："
                             ).arg(pG).arg(pS).arg(pR).arg(pH).arg(topHouseName);

    m_resultLabel->setText(resultText);
}

void SortingPage::onHouseClicked(const QString& house) {
    emit finished(house);
}

void SortingPage::resetQuiz() {
    m_current = 0;
    m_scoreG = 0; m_scoreS = 0; m_scoreR = 0; m_scoreH = 0;
    m_quizWidget->show();
    m_resultWidget->hide();
    showQuestion(0);
}
