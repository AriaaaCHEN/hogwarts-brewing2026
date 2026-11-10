
#include "sortingpage.h"
#include "../gamedata.h"

#include <QFont>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonParseError>
#include <QMessageBox>
#include <QStringList>
#include <QDebug>
#include <QCloseEvent>
#include <cmath>
#include <limits>

// ================= 构造函数 =================

SortingPage::SortingPage(QWidget *parent)
    : QWidget(parent)
{
    setStyleSheet("background-color: #F5EBD2;");

    // ================= 标题 =================
    QLabel *title = new QLabel("分院仪式", this);
    title->setGeometry(540, 50, 200, 60);
    QFont titleFont("Microsoft YaHei", 28, QFont::Bold);
    title->setFont(titleFont);
    title->setStyleSheet("color: #1B4D3E;");
    title->setAlignment(Qt::AlignCenter);

    // ================= 答题区域 =================
    m_quizWidget = new QWidget(this);
    m_quizWidget->setGeometry(0, 120, 1280, 600);

    m_questionLabel = new QLabel("题目加载中...", m_quizWidget);
    m_questionLabel->setGeometry(100, 50, 1080, 80);
    QFont qFont("Microsoft YaHei", 22, QFont::Bold);
    m_questionLabel->setFont(qFont);
    m_questionLabel->setStyleSheet("color: #333;");
    m_questionLabel->setAlignment(Qt::AlignCenter);
    m_questionLabel->setWordWrap(true);

    m_optionsWidget = new QWidget(m_quizWidget);
    m_optionsWidget->setGeometry(240, 150, 800, 400);

    // ================= 结果区域 =================
    m_resultWidget = new QWidget(this);
    m_resultWidget->setGeometry(0, 120, 1280, 600);
    m_resultWidget->hide();

    m_resultLabel = new QLabel("分院帽正在思考...", m_resultWidget);
    // 调整高度和坐标，防止文字被裁切
    m_resultLabel->setGeometry(80, 10, 1120, 260);
    // 结果文本专门使用小一点的 16 号字体
    QFont resultFont("Microsoft YaHei", 16, QFont::Bold);
    m_resultLabel->setFont(resultFont);
    m_resultLabel->setStyleSheet("color: #1B4D3E;");
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setWordWrap(true);

    // ================= 学院选择按钮 =================
    QFont houseFont("Microsoft YaHei", 18, QFont::Bold);
    QStringList houseNames = {"格兰芬多", "斯莱特林", "拉文克劳", "赫奇帕奇"};
    QStringList houseIds = {"gryffindor", "slytherin", "ravenclaw", "hufflepuff"};
    QStringList colors = {"#AE0001", "#2A623D", "#222F5B", "#ECB939"};

    for (int i = 0; i < 4; ++i) {
        QPushButton *btn = new QPushButton(houseNames[i], m_resultWidget);
        btn->setGeometry(160 + i * 240, 300, 180, 180);
        btn->setFont(houseFont);
        btn->setStyleSheet(QString(
                               "QPushButton { background-color: %1; color: white; border: 2px solid transparent; border-radius: 80px; }"
                               "QPushButton:hover { border: 4px solid #D4AF37; }"
                               "QPushButton:pressed { background-color: rgba(0, 0, 0, 0.2); border: 4px solid #F5EBD2; }"
                               ).arg(colors[i]));

        QString hId = houseIds[i];
        connect(btn, &QPushButton::clicked, this, [this, hId]() {
            onHouseClicked(hId);
        });
    }

    // ================= 加载题目 =================
    loadQuizFromJson();
    showQuestion(0);
}

// ================= 从 JSON 加载分院题目 =================

void SortingPage::loadQuizFromJson()
{
    m_questions.clear();
    m_dataValid = false;

    QFile file(":/assets/data/story.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "错误：无法打开 story.json，分院测试数据加载失败！";
        return;
    }

    const QByteArray jsonData = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "错误：story.json 解析失败或根节点不是对象！";
        return;
    }

    QJsonArray quizArray = doc.object().value("sorting_quiz").toArray();
    if (quizArray.isEmpty()) {
        qWarning() << "错误：sorting_quiz 题目列表为空！";
        return;
    }

    for (int i = 0; i < quizArray.size(); ++i) {
        QJsonObject qObj = quizArray.at(i).toObject();
        QString qText = qObj.value("question").toString();

        if (qText.isEmpty()) {
            qWarning() << "警告：第" << i + 1 << "道题没有 question 字段，已跳过。";
            continue;
        }

        QuizQuestion question;
        question.text = qText;

        QJsonArray optionsArray = qObj.value("options").toArray();
        for (int j = 0; j < optionsArray.size(); ++j) {
            QJsonObject optObj = optionsArray.at(j).toObject();
            QString optText = optObj.value("text").toString();

            if (optText.isEmpty()) continue;

            QuizOption option;
            option.text = optText;

            // 放宽校验，即使缺少字段，也默认给 0
            option.gScore = optObj.value("gryffindor").toInt(0);
            option.sScore = optObj.value("slytherin").toInt(0);
            option.rScore = optObj.value("ravenclaw").toInt(0);
            option.hScore = optObj.value("hufflepuff").toInt(0);

            question.options.append(option);
        }

        if (!question.options.isEmpty()) {
            m_questions.append(question);
        }
    }

    if (!m_questions.isEmpty()) {
        m_dataValid = true;
        qDebug() << "成功加载" << m_questions.size() << "道题！";
    }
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

    if (!m_dataValid || m_questions.isEmpty()) {
        m_questionLabel->setText("数据加载失败，请检查分院测试数据。");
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

    const int buttonWidth = 600;
    const int buttonHeight = 60;
    const int spacing = 20;

    const int optionCount = question.options.size();
    const int totalHeight = optionCount * buttonHeight + (optionCount - 1) * spacing;
    int startY = (400 - totalHeight) / 2;
    if (startY < 0) startY = 0;

    for (int i = 0; i < optionCount; ++i) {
        const QuizOption &option = question.options.at(i);

        QPushButton *btn = new QPushButton(option.text, m_optionsWidget);
        btn->setGeometry(
            100,
            startY + i * (buttonHeight + spacing),
            buttonWidth,
            buttonHeight
            );

        btn->setStyleSheet(
            "QPushButton { font-size: 18px; background-color: white; color: #333; border: 1px solid #1B4D3E; border-radius: 5px; }"
            "QPushButton:hover { background-color: #E8F5E9; border: 2px solid #1B4D3E; }"
            "QPushButton:pressed { background-color: #A5D6A7; border: 2px solid #1B4D3E; color: #000; }"
            );

        btn->setCursor(Qt::PointingHandCursor);

        connect(btn, &QPushButton::clicked, this, [this, i]() {
            onOptionClicked(i);
        });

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

// ================= 显示分院结果 =================

void SortingPage::showResult()
{
    if (!m_dataValid || m_questions.isEmpty()) return;

    m_quizWidget->hide();
    m_resultWidget->show();

    qint64 total = m_scoreG + m_scoreS + m_scoreR + m_scoreH;
    if (total <= 0) total = 1;

    int pG = qRound(m_scoreG * 100.0 / total);
    int pS = qRound(m_scoreS * 100.0 / total);
    int pR = qRound(m_scoreR * 100.0 / total);
    int pH = qRound(m_scoreH * 100.0 / total);

    QString topHouseName = "格兰芬多";
    qint64 maxScore = m_scoreG;

    if (m_scoreS > maxScore) {
        maxScore = m_scoreS;
        topHouseName = "斯莱特林";
    }

    if (m_scoreR > maxScore) {
        maxScore = m_scoreR;
        topHouseName = "拉文克劳";
    }

    if (m_scoreH > maxScore) {
        maxScore = m_scoreH;
        topHouseName = "赫奇帕奇";
    }

    QString resultText = QString(
                             "测试完成！\n"
                             "格兰芬多：%1%   斯莱特林：%2%   拉文克劳：%3%   赫奇帕奇：%4%\n\n"
                             "帽子说：你的心里 %5 占了最大一块，\n"
                             "但帽子最看重的，永远是你自己的选择。\n"
                             "请点选你心仪的学院："
                             ).arg(pG).arg(pS).arg(pR).arg(pH).arg(topHouseName);

    m_resultLabel->setText(resultText);
}

// ================= 选择学院 =================

void SortingPage::onHouseClicked(const QString &house)
{
    // 根据学院 ID 获取对应缩写
    QString abbreviation;

    if (house == "gryffindor") {
        abbreviation = "g";
    }
    else if (house == "slytherin") {
        abbreviation = "s";
    }
    else if (house == "ravenclaw") {
        abbreviation = "r";
    }
    else if (house == "hufflepuff") {
        abbreviation = "h";
    }

    // 默认兜底文案
    QString confirmText = "分院帽说：你确定要选择这个学院吗？";

    if (!abbreviation.isEmpty()) {
        QFile file(":/assets/data/story.json");

        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QByteArray jsonData = file.readAll();
            file.close();

            QJsonParseError parseError;
            QJsonDocument doc = QJsonDocument::fromJson(
                jsonData,
                &parseError
                );

            if (parseError.error == QJsonParseError::NoError
                && doc.isObject()) {

                QJsonObject root = doc.object();
                QJsonArray nodes = root.value("nodes").toArray();

                QString targetId = "sorting_pick_" + abbreviation;

                // 查找对应学院的分院劝学节点
                for (const QJsonValue &value : nodes) {
                    if (!value.isObject()) {
                        continue;
                    }

                    QJsonObject node = value.toObject();

                    if (node.value("id").toString() != targetId) {
                        continue;
                    }

                    QJsonArray lines = node.value("lines").toArray();
                    QStringList dialogueLines;

                    for (const QJsonValue &lineValue : lines) {
                        if (lineValue.isString()) {
                            dialogueLines.append(lineValue.toString());
                        }
                    }

                    // 将多条台词拼接起来
                    QString dialogue = dialogueLines.join("");

                    if (!dialogue.trimmed().isEmpty()) {
                        confirmText = QString(
                                          "分院帽说：%1\n\n你确定要选择这个学院吗？"
                                          ).arg(dialogue);
                    }

                    break;
                }
            }
        }
    }

    // 弹出确认框，默认选中 No
    QMessageBox::StandardButton result = QMessageBox::question(
        this,
        "确认学院选择",
        confirmText,
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    // 只有点击 Yes 才正式选择学院
    if (result == QMessageBox::Yes) {
        emit finished(house);
    }

    // 点击 No 不做任何处理，留在当前页面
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

    showQuestion(0);
}

// ================= 拦截窗口关闭 =================

void SortingPage::closeEvent(QCloseEvent *event)
{
    event->ignore();
    emit requestClose();
}
