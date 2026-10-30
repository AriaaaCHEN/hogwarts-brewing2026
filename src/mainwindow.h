#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QStackedWidget;
class QWidget;
class TitlePage;
class SortingPage;
class SortingHatPage;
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
    void continueGame();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override; // 新增：用于居中容器

private:
    QWidget *m_centralWidget = nullptr; // 固定 1280x720 容器
    QStackedWidget *m_stack = nullptr;

    TitlePage   *m_titlePage   = nullptr;
    SortingPage *m_sortingPage = nullptr;
    SortingHatPage *m_sortingHatPage = nullptr;
    StoryPage   *m_storyPage   = nullptr;
    BrewingPage *m_brewingPage = nullptr;
    DialogPage  *m_dialogPage  = nullptr;
};

#endif // MAINWINDOW_H