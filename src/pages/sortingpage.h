#ifndef SORTINGPAGE_H
#define SORTINGPAGE_H

#include <QWidget>
#include <QList>
#include <QString>
#include <QLabel>
#include <QPushButton>
#include <QJsonArray>

class QCloseEvent;

class SortingPage : public QWidget
{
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

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    int m_current = 0;

    qint64 m_scoreG = 0;
    qint64 m_scoreS = 0;
    qint64 m_scoreR = 0;
    qint64 m_scoreH = 0;

    bool m_dataValid = false;

    QLabel *m_questionLabel = nullptr;
    QWidget *m_quizWidget = nullptr;
    QWidget *m_optionsWidget = nullptr;

    QWidget *m_resultWidget = nullptr;
    QLabel *m_resultLabel = nullptr;

    QList<QPushButton*> m_optionButtons;

    struct QuizOption
    {
        QString text;
        int gScore = 0;
        int sScore = 0;
        int rScore = 0;
        int hScore = 0;
    };

    struct QuizQuestion
    {
        QString text;
        QList<QuizOption> options;
    };

    QList<QuizQuestion> m_questions;
};

#endif // SORTINGPAGE_H