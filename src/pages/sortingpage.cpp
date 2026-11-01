#include "sortingpage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFont>
#include "../gamedata.h"

SortingPage::SortingPage(QWidget *parent) : QWidget(parent) {
    this->setStyleSheet("background-color: #F5EBD2;"); // 羊皮纸背景
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setAlignment(Qt::AlignCenter);

    // ================= 答题区 =================
    m_quizWidget = new QWidget(this);
    QVBoxLayout *quizLayout = new QVBoxLayout(m_quizWidget);
    
    m_questionLabel = new QLabel("题目", m_quizWidget);
    QFont qFont("Microsoft YaHei", 24, QFont::Bold);
    m_questionLabel->setFont(qFont);
    m_questionLabel->setStyleSheet("color: #1B4D3E;");
    m_questionLabel->setAlignment(Qt::AlignCenter);
    quizLayout->addWidget(m_questionLabel);
    quizLayout->addSpacing(30);

    m_optionsLayout = new QVBoxLayout();
    quizLayout->addLayout(m_optionsLayout);

    mainLayout->addWidget(m_quizWidget);

    // ================= 结果区 =================
    m_resultWidget = new QWidget(this);
    QVBoxLayout *resultLayout = new QVBoxLayout(m_resultWidget);
    
    m_resultLabel = new QLabel("分院帽正在思考...", m_resultWidget);
    m_resultLabel->setFont(qFont);
    m_resultLabel->setStyleSheet("color: #1B4D3E;");
    m_resultLabel->setAlignment(Qt::AlignCenter);
    resultLayout->addWidget(m_resultLabel);
    resultLayout->addSpacing(50);

    // 四个学院按钮（绝对坐标或横向布局）
    QHBoxLayout *housesLayout = new QHBoxLayout();
    QPushButton *btnG = new QPushButton("格兰芬多", m_resultWidget);
    QPushButton *btnS = new QPushButton("斯莱特林", m_resultWidget);
    QPushButton *btnR = new QPushButton("拉文克劳", m_resultWidget);
    QPushButton *btnH = new QPushButton("赫奇帕奇", m_resultWidget);
    
    QFont houseFont("Microsoft YaHei", 16);
    QList<QPushButton*> houseBtns = {btnG, btnS, btnR, btnH};
    QStringList houseIds = {"gryffindor", "slytherin", "ravenclaw", "hufflepuff"};
    QStringList colors = {"#AE0001", "#2A623D", "#222F5B", "#ECB939"}; // 四学院代表色

    for (int i = 0; i < 4; ++i) {
        houseBtns[i]->setFixedSize(160, 160);
        houseBtns[i]->setFont(houseFont);
        houseBtns[i]->setStyleSheet(QString("background-color: %1; color: white; border-radius: 80px;").arg(colors[i]));
        housesLayout->addWidget(houseBtns[i]);
        QString hId = houseIds[i];
        connect(houseBtns[i], &QPushButton::clicked, this, [this, hId]() { onHouseClicked(hId); });
    }
    resultLayout->addLayout(housesLayout);

    mainLayout->addWidget(m_resultWidget);
    m_resultWidget->hide(); // 一开始先藏起来

    initQuestions();
    showQuestion(0);
}

void SortingPage::initQuestions() {
    // 写死 5 道题（可以等 D 交了 story.json 后改为读取）
    m_questions.append({"开学第一天早上，你最期待什么？", 
        {"去球场看魁地奇训练", "在图书馆翻到一本禁书", "和室友一起吃早餐交朋友", "想想新学期怎么当上干部"},
        {3,0,0,0}, {0,0,0,3}, {0,3,0,0}, {0,0,3,0}});
    m_questions.append({"遇到困难时，你倾向于？", 
        {"直接冲上去硬刚", "想个聪明的办法解决", "找朋友一起商量", "默默努力解决"},
        {3,0,0,0}, {0,3,0,0}, {0,0,3,0}, {0,0,0,3}});
    m_questions.append({"你最喜欢哪种魔法课？", 
        {"黑魔法防御术", "魔药学", "天文学", "草药学"},
        {3,0,0,0}, {0,3,0,0}, {0,0,3,0}, {0,0,0,3}});
    m_questions.append({"如果你的朋友被欺负了，你会？", 
        {"直接站出来保护他", "暗中用计谋报复对方", "帮他分析问题所在", "陪着他安慰他"},
        {3,0,0,0}, {0,3,0,0}, {0,0,3,0}, {0,0,0,3}});
    m_questions.append({"你希望别人怎么评价你？", 
        {"勇敢", "野心", "聪明", "忠诚"},
        {3,0,0,0}, {0,3,0,0}, {0,0,3,0}, {0,0,0,3}});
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
    const Question &q = m_questions[idx];
    m_questionLabel->setText(q.text);

    clearLayout(m_optionsLayout);

    for (int i = 0; i < 4; ++i) {
        QPushButton *btn = new QPushButton(q.options[i], this);
        btn->setFixedSize(600, 50);
        btn->setStyleSheet("font-size: 18px; background-color: white; color: #333; border: 1px solid #1B4D3E; border-radius: 5px;");
        
        // 用 lambda 捕获选项索引
        connect(btn, &QPushButton::clicked, this, [this, i]() { onOptionClicked(i); });
        m_optionsLayout->addWidget(btn, 0, Qt::AlignCenter);
    }
}

void SortingPage::onOptionClicked(int optionIdx) {
    const Question &q = m_questions[m_current];
    m_scoreG += q.gScore[optionIdx];
    m_scoreS += q.sScore[optionIdx];
    m_scoreR += q.rScore[optionIdx];
    m_scoreH += q.hScore[optionIdx];

    showQuestion(m_current + 1);
}

void SortingPage::showResult() {
    m_quizWidget->hide();
    m_resultWidget->show();

    // 计算百分比
    int total = m_scoreG + m_scoreS + m_scoreR + m_scoreH;
    if (total == 0) total = 1;
    
    int pG = (m_scoreG * 100) / total;
    int pS = (m_scoreS * 100) / total;
    int pR = (m_scoreR * 100) / total;
    int pH = (m_scoreH * 100) / total;

        // 找出分数最高的学院
    QString topHouseName = "格兰芬多";
    int maxScore = m_scoreG;
    if (m_scoreS > maxScore) { maxScore = m_scoreS; topHouseName = "斯莱特林"; }
    if (m_scoreR > maxScore) { maxScore = m_scoreR; topHouseName = "拉文克劳"; }
    if (m_scoreH > maxScore) { maxScore = m_scoreH; topHouseName = "赫奇帕奇"; }

    QString resultText = QString(
        "测试完成！\n\n"
        "格兰芬多：%1%\n"
        "斯莱特林：%2%\n"
        "拉文克劳：%3%\n"
        "赫奇帕奇：%4%\n\n"
        "帽子说：你的心里 %5 占了最大一块，\n"
        "但帽子最看重的，永远是你自己的选择。\n"
        "请点选你心仪的学院："
    ).arg(pG).arg(pS).arg(pR).arg(pH).arg(topHouseName); // 把 %5 填进去

    m_resultLabel->setText(resultText);

    m_resultLabel->setText(resultText);
}

void SortingPage::onHouseClicked(const QString& house) {
    // 把学院名写进存档
    GameData::instance().save().house = house;

    // 发信号通知 MainWindow 切页
    emit finished(house);
}

void SortingPage::resetQuiz() {
    m_current = 0;
    m_scoreG = 0; m_scoreS = 0; m_scoreR = 0; m_scoreH = 0;
    m_quizWidget->show();
    m_resultWidget->hide();
    showQuestion(0); // 重新从第一题开始
}