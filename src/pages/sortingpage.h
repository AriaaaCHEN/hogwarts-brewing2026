#ifndef SORTINGPAGE_H
#define SORTINGPAGE_H
#include <QWidget>
#include <QList>
#include <QString>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include <QJsonArray> // 新增

class SortingPage : public QWidget {
    Q_OBJECT
public:
    explicit SortingPage(QWidget *parent = nullptr);
    void resetQuiz();

signals:
    void finished(const QString& house);

private slots:
    void onOptionClicked(int optionIdx);
    void onHouseClicked(const QString& house);

private:
    void showQuestion(int idx);
    void showResult();
    void clearLayout(QLayout *layout);
    void loadQuizFromJson(); // 👈 新增

    int m_current = 0;
    int m_scoreG = 0, m_scoreS = 0, m_scoreR = 0, m_scoreH = 0;
    
    QLabel *m_questionLabel = nullptr;
    QVBoxLayout *m_optionsLayout = nullptr;
    QWidget *m_quizWidget = nullptr;
    QWidget *m_resultWidget = nullptr;
    QLabel *m_resultLabel = nullptr;
    
    // 全新的题目数据结构，完全对齐 D 的 JSON 格式
    struct QuizOption {
        QString text;
        int gScore, sScore, rScore, hScore;
    };
    struct QuizQuestion {
        QString text;
        QList<QuizOption> options;
    };
    QList<QuizQuestion> m_questions;
};

#endif