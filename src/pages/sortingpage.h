#ifndef SORTINGPAGE_H
#define SORTINGPAGE_H
#include <QWidget>
#include <QList>
#include <QString>

class QLabel;
class QVBoxLayout;
class QHBoxLayout;
class QPushButton;

class SortingPage : public QWidget {
    Q_OBJECT
public:
    explicit SortingPage(QWidget *parent = nullptr);
    void resetQuiz();

signals:
    void finished(const QString& house); // 选完学院发信号给 MainWindow

private slots:
    void onOptionClicked(int optionIdx);
    void onHouseClicked(const QString& house);

private:
    void showQuestion(int idx);
    void showResult();
    void clearLayout(QLayout *layout);

    int m_current = 0;
    int m_scoreG = 0, m_scoreS = 0, m_scoreR = 0, m_scoreH = 0; // 四学院分数
    
    QLabel *m_questionLabel = nullptr;
    QVBoxLayout *m_optionsLayout = nullptr;
    
    // 用于隐藏/显示答题区和结果区
    QWidget *m_quizWidget = nullptr;
    QWidget *m_resultWidget = nullptr;
    QLabel *m_resultLabel = nullptr;
    
    // 初始化题目数据（写死在代码里）
    struct Question {
        QString text;
        QString options[4];
        int gScore[4]; // 四个选项分别给格兰芬多加多少分
        int sScore[4];
        int rScore[4];
        int hScore[4];
    };
    QList<Question> m_questions;
    void initQuestions();
};
#endif