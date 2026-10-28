
#include "sortingpage.h"

#include <QPushButton>
#include <QLabel>
#include <QFont>
#include <QResizeEvent>
#include <QPalette>
#include <QStringList>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonParseError>
#include <QDebug>

#include "../gamedata.h"

SortingPage::SortingPage(QWidget *parent)
    : QWidget(parent)
{
    // 羊皮纸背景，随页面尺寸铺满
    setAutoFillBackground(true);

    QPalette pagePalette = palette();
    pagePalette.setColor(QPalette::Window, QColor("#F5EBD2"));
    setPalette(pagePalette);

    // ================= 答题区 =================
    m_quizWidget = new QWidget(this);
    m_quizWidget->setStyleSheet("background: transparent;");

    m_questionLabel = new QLabel("题目", m_quizWidget);

    QFont qFont("Microsoft YaHei", 24, QFont::Bold);

    m_questionLabel->setFont(qFont);
    m_questionLabel->setStyleSheet("color: #1B4D3E;");
    m_questionLabel->setAlignment(Qt::AlignCenter);
    m_questionLabel->setWordWrap(true);

    // ================= 结果区 =================
    m_resultWidget = new QWidget(this);
    m_resultWidget->setStyleSheet("background: transparent;");

    m_resultLabel = new QLabel("分院帽正在思考...", m_resultWidget);
    m_resultLabel->setFont(qFont);
    m_resultLabel->setStyleSheet("color: #1B4D3E;");
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setWordWrap(true);

    // ================= 学院按钮 =================
    QFont houseFont("Microsoft YaHei", 16);

    m_btnG = new QPushButton("格兰芬多", m_resultWidget);
    m_btnS = new QPushButton("斯莱特林", m_resultWidget);
    m_btnR = new QPushButton("拉文克劳", m_resultWidget);
    m_btnH = new QPushButton("赫奇帕奇", m_resultWidget);

    QList<QPushButton*> houseBtns = {
        m_btnG, m_btnS, m_btnR, m_btnH
    };

    QStringList houseIds = {
        "gryffindor",
        "slytherin",
        "ravenclaw",
        "hufflepuff"
    };

    QStringList colors = {
        "#AE0001",
        "#2A623D",
        "#222F5B",
        "#ECB939"
    };

    for (int i = 0; i < houseBtns.size(); ++i) {
        QPushButton *btn = houseBtns[i];

        btn->setFont(houseFont);

        // 保留学院代表色，增加悬停和按下反馈
        btn->setStyleSheet(
            QString(
                "QPushButton {"
                "    background-color: %1;"
                "    color: white;"
                "    border: 2px solid transparent;"
                "    border-radius: 80px;"
                "}"
                "QPushButton:hover {"
                "    border: 3px solid #D4AF37;"
                "}"
                "QPushButton:pressed {"
                "    border: 4px solid #F5EBD2;"
                "}"
                ).arg(colors[i])
            );

        const QString houseId = houseIds[i];

        connect(
            btn,
            &QPushButton::clicked,
            this,
            [this, houseId]() {
                onHouseClicked(houseId);
            }
            );
    }

    // 初始隐藏结果区
    m_resultWidget->hide();

    // 初始化题目
    initQuestions();

    // 根据当前窗口尺寸设置控件位置
    updatePageGeometry();

    // 显示第一题
    showQuestion(0);
}

void SortingPage::initQuestions()
{
    // 第 1 题
    m_questions.append({
        "开学第一天早上，你最期待什么？",
        {
            "去球场看魁地奇训练",
            "在图书馆翻到一本禁书",
            "和室友一起吃早餐交朋友",
            "想想新学期怎么当上干部"
        },
        {3, 0, 0, 0},
        {0, 0, 0, 3},
        {0, 3, 0, 0},
        {0, 0, 3, 0}
    });

    // 第 2 题
    m_questions.append({
        "遇到困难时，你倾向于？",
        {
            "直接冲上去硬刚",
            "想个聪明的办法解决",
            "找朋友一起商量",
            "默默努力解决"
        },
        {3, 0, 0, 0},
        {0, 3, 0, 0},
        {0, 0, 3, 0},
        {0, 0, 0, 3}
    });

    // 第 3 题
    m_questions.append({
        "你最喜欢哪种魔法课？",
        {
            "黑魔法防御术",
            "魔药学",
            "天文学",
            "草药学"
        },
        {3, 0, 0, 0},
        {0, 3, 0, 0},
        {0, 0, 3, 0},
        {0, 0, 0, 3}
    });

    // 第 4 题
    m_questions.append({
        "如果你的朋友被欺负了，你会？",
        {
            "直接站出来保护他",
            "暗中用计谋报复对方",
            "帮他分析问题所在",
            "陪着他安慰他"
        },
        {3, 0, 0, 0},
        {0, 3, 0, 0},
        {0, 0, 3, 0},
        {0, 0, 0, 3}
    });

    // 第 5 题
    m_questions.append({
        "你希望别人怎么评价你？",
        {
            "勇敢",
            "野心",
            "聪明",
            "忠诚"
        },
        {3, 0, 0, 0},
        {0, 3, 0, 0},
        {0, 0, 3, 0},
        {0, 0, 0, 3}
    });
}

void SortingPage::updatePageGeometry()
{
    const int pageWidth = width();
    const int pageHeight = height();

    // 答题区和结果区覆盖整个页面
    m_quizWidget->setGeometry(
        0, 0,
        pageWidth,
        pageHeight
        );

    m_resultWidget->setGeometry(
        0, 0,
        pageWidth,
        pageHeight
        );

    // 题目居中
    m_questionLabel->setGeometry(
        (pageWidth - 800) / 2,
        100,
        800,
        60
        );

    // 结果文字区域居中
    m_resultLabel->setGeometry(
        (pageWidth - 800) / 2,
        100,
        800,
        300
        );

    // 四个学院按钮整体居中
    const int startX = (pageWidth - 760) / 2;
    const int houseY = pageHeight - 270;

    QList<QPushButton*> houseBtns = {
        m_btnG, m_btnS, m_btnR, m_btnH
    };

    for (int i = 0; i < houseBtns.size(); ++i) {
        houseBtns[i]->setGeometry(
            startX + i * 200,
            houseY,
            160,
            160
            );
    }

    // 调整当前选项按钮的位置
    for (int i = 0; i < m_optionBtns.size(); ++i) {
        m_optionBtns[i]->setGeometry(
            (pageWidth - 600) / 2,
            200 + i * 70,
            600,
            50
            );
    }
}

void SortingPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updatePageGeometry();
}

void SortingPage::showQuestion(int idx)
{
    if (idx >= m_questions.size()) {
        showResult();
        return;
    }

    m_current = idx;

    const Question &q = m_questions[idx];
    m_questionLabel->setText(q.text);

    // 删除上一题的选项按钮
    for (QPushButton *btn : m_optionBtns) {
        btn->hide();
        btn->deleteLater();
    }

    m_optionBtns.clear();

    // 创建当前题目的四个选项
    for (int i = 0; i < 4; ++i) {
        QPushButton *btn = new QPushButton(
            q.options[i],
            m_quizWidget
            );

        btn->setGeometry(
            (width() - 600) / 2,
            200 + i * 70,
            600,
            50
            );

        // 默认、悬停和按下状态
        btn->setStyleSheet(
            "QPushButton {"
            "    font-size: 18px;"
            "    background-color: white;"
            "    color: #333;"
            "    border: 1px solid #1B4D3E;"
            "    border-radius: 5px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #E8F5E9;"
            "    border: 2px solid #1B4D3E;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #C8E6C9;"
            "    border: 2px solid #1B4D3E;"
            "}"
            );

        connect(
            btn,
            &QPushButton::clicked,
            this,
            [this, i]() {
                onOptionClicked(i);
            }
            );

        m_optionBtns.append(btn);

        // 显式显示按钮
        btn->show();
    }

    m_quizWidget->show();
    m_resultWidget->hide();
    m_questionLabel->show();
}

void SortingPage::onOptionClicked(int optionIdx)
{
    if (m_current < 0 || m_current >= m_questions.size()) {
        return;
    }

    if (optionIdx < 0 || optionIdx >= 4) {
        return;
    }

    const Question &q = m_questions[m_current];

    m_scoreG += q.gScore[optionIdx];
    m_scoreS += q.sScore[optionIdx];
    m_scoreR += q.rScore[optionIdx];
    m_scoreH += q.hScore[optionIdx];

    showQuestion(m_current + 1);
}


void SortingPage::showResult()
{
    // 切换到结果页面
    m_quizWidget->hide();
    m_resultWidget->show();

    // ================= 1. 计算学院百分比 =================

    const int total = qMax(
        1,
        m_scoreG + m_scoreS + m_scoreR + m_scoreH
        );

    const int pG = m_scoreG * 100 / total;
    const int pS = m_scoreS * 100 / total;
    const int pR = m_scoreR * 100 / total;
    const int pH = m_scoreH * 100 / total;

    // ================= 2. 计算最高学院 =================

    QString topHouseName = QStringLiteral("格兰芬多");
    int maxScore = m_scoreG;

    if (m_scoreS > maxScore) {
        maxScore = m_scoreS;
        topHouseName = QStringLiteral("斯莱特林");
    }

    if (m_scoreR > maxScore) {
        maxScore = m_scoreR;
        topHouseName = QStringLiteral("拉文克劳");
    }

    if (m_scoreH > maxScore) {
        maxScore = m_scoreH;
        topHouseName = QStringLiteral("赫奇帕奇");
    }

    // ================= 3. 读取 JSON 剧情 =================

    const QString filePath =
        QStringLiteral(":/assets/data/story.json");

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "无法打开分院结果剧情文件：" << filePath;

        m_resultLabel->setText(
            QStringLiteral("分院结果加载失败，请检查游戏资源文件。")
            );

        return;
    }

    const QByteArray jsonData = file.readAll();
    file.close();

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "分院结果 JSON 解析失败："
                   << parseError.errorString();

        m_resultLabel->setText(
            QStringLiteral("分院结果加载失败，请检查 JSON 格式。")
            );

        return;
    }

    if (!document.isObject()) {
        qWarning() << "分院结果 JSON 根节点不是对象。";

        m_resultLabel->setText(
            QStringLiteral("分院结果加载失败，JSON 结构不正确。")
            );

        return;
    }

    const QJsonObject rootObject = document.object();
    const QJsonValue nodesValue = rootObject.value("nodes");

    if (!nodesValue.isArray()) {
        qWarning() << "分院结果 JSON 缺少 nodes 数组。";

        m_resultLabel->setText(
            QStringLiteral("分院结果加载失败，未找到剧情节点。")
            );

        return;
    }

    const QJsonArray nodes = nodesValue.toArray();

    // ================= 4. 查找 sorting_result 节点 =================

    QString resultTemplate;

    for (const QJsonValue &nodeValue : nodes) {
        if (!nodeValue.isObject()) {
            continue;
        }

        const QJsonObject nodeObject = nodeValue.toObject();

        if (nodeObject.value("id").toString()
            != QStringLiteral("sorting_result")) {
            continue;
        }

        const QJsonValue textValue = nodeObject.value("text");

        if (!textValue.isString()) {
            qWarning() << "sorting_result 节点的 text 字段不是字符串。";
            break;
        }

        resultTemplate = textValue.toString().trimmed();
        break;
    }

    if (resultTemplate.isEmpty()) {
        qWarning() << "未找到有效的 sorting_result 剧情文本。";

        m_resultLabel->setText(
            QStringLiteral("分院结果加载失败，未找到有效的结果台词。")
            );

        return;
    }

    // ================= 5. 替换占位符 =================

    resultTemplate.replace(
        QStringLiteral("[top_house]"),
        topHouseName
        );

    // 使用 arg 按顺序替换 %1、%2、%3、%4
    const QString resultText = QString(resultTemplate)
                                   .arg(pG)
                                   .arg(pS)
                                   .arg(pR)
                                   .arg(pH);

    // ================= 6. 显示结果 =================

    m_resultLabel->setText(resultText);
}

void SortingPage::onHouseClicked(const QString& house)
{
    // 把学院名写进存档
    GameData::instance().save().house = house;

    // 通知 MainWindow 切页
    emit finished(house);
}

void SortingPage::resetQuiz()
{
    m_current = 0;

    m_scoreG = 0;
    m_scoreS = 0;
    m_scoreR = 0;
    m_scoreH = 0;

    m_resultWidget->hide();
    m_quizWidget->show();

    showQuestion(0);
}
