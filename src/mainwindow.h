#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QString>

class QStackedWidget;
class TitlePage;
class SortingPage;
class SortingHatPage; // 【新增】分院帽前置页
class StoryPage;
class BrewingPage;
class DialogPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void showTitle();
    void showSorting();
    void showStory(const QString& nodeId);
    void showBrewing(int taskId);
    void showDialog(const QString& charId);
    void continueGame(); // 恢复存档并跳转

private:
    QStackedWidget *m_stack = nullptr;
    TitlePage   *m_titlePage   = nullptr;
    SortingPage *m_sortingPage = nullptr;
    SortingHatPage *m_sortingHatPage = nullptr; // 【新增】分院帽前置页变量
    StoryPage   *m_storyPage   = nullptr;
    BrewingPage *m_brewingPage = nullptr;
    DialogPage  *m_dialogPage  = nullptr;

protected:
    void keyPressEvent(QKeyEvent *event) override;
};
#endif