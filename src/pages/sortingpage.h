#ifndef SORTINGPAGE_H
#define SORTINGPAGE_H

#include <QWidget>
#include <QStringList>
#include <QCloseEvent>

class QLabel;
class QPushButton;
class QWidget;
class SortingQuizBackground; // 前置声明

class SortingPage : public QWidget {
    Q_OBJECT
public:
    explicit SortingPage(QWidget *parent = nullptr);
    void resetQuiz();

signals:
    void finished(const QString& house);
    void requestClose();

private slots:
    void onOptionClicked(int optionIdx);
    void onHouseClicked(const QString& house);

private:
    void showQuestion(int idx);
    void showResult();
    void clearOptionButtons();
    void loadQuizFromJson();

    int m_current = 0;
    int m_scoreG = 0, m_scoreS = 0, m_scoreR = 0, m_scoreH = 0;
    
    QLabel *m_questionLabel = nullptr;
    QWidget *m_optionsWidget = nullptr;
    QWidget *m_quizWidget = nullptr;
    QWidget *m_resultWidget = nullptr;
    QLabel *m_resultLabel = nullptr;
    
    QList<QPushButton*> m_optionButtons; 

    // 数据校验相关
    bool m_dataValid = false;

    // 背景图管理器
    SortingQuizBackground *m_bgWidget = nullptr;

    // 数据结构
    struct QuizOption {
        QString text;
        int gScore, sScore, rScore, hScore;
    };
    struct QuizQuestion {
        QString text;
        QList<QuizOption> options;
    };
    QList<QuizQuestion> m_questions;

protected:
    void closeEvent(QCloseEvent *event) override;
};

#endif // SORTINGPAGE_H