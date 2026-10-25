#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QString>

class QStackedWidget;
class TitlePage;
class SortingPage;
class StoryPage;
class BrewingPage;
class DialogPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 页面切换接口
    void showTitle();
    void showSorting();
    void showStory(const QString& nodeId);
    void showBrewing(int taskId);
    void showDialog(const QString& charId);

private:
    QStackedWidget *m_stack = nullptr;
    
    // 这 5 个页面指针就是在报错里缺失的
    TitlePage   *m_titlePage   = nullptr;
    SortingPage *m_sortingPage = nullptr;
    StoryPage   *m_storyPage   = nullptr;
    BrewingPage *m_brewingPage = nullptr;
    DialogPage  *m_dialogPage  = nullptr;
};
#endif