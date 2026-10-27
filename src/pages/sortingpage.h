
#ifndef SORTINGPAGE_H
#define SORTINGPAGE_H

#include <QWidget>
#include <QList>
#include <QString>

class QLabel;
class QPushButton;
class QResizeEvent;

class SortingPage : public QWidget
{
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
    void initQuestions();
    void showQuestion(int idx);
    void showResult();
    void updatePageGeometry();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    int m_current = 0;

    int m_scoreG = 0;
    int m_scoreS = 0;
    int m_scoreR = 0;
    int m_scoreH = 0;

    QLabel *m_questionLabel = nullptr;
    QList<QPushButton*> m_optionBtns;

    QWidget *m_quizWidget = nullptr;
    QWidget *m_resultWidget = nullptr;
    QLabel *m_resultLabel = nullptr;

    QPushButton *m_btnG = nullptr;
    QPushButton *m_btnS = nullptr;
    QPushButton *m_btnR = nullptr;
    QPushButton *m_btnH = nullptr;

    struct Question
    {
        QString text;
        QString options[4];

        int gScore[4];
        int sScore[4];
        int rScore[4];
        int hScore[4];
    };

    QList<Question> m_questions;
};

#endif
