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
class ChatListPage;
class ChatDialog;
class MenuDialog;
class TaskDialog;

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
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget *m_centralWidget = nullptr;
    QStackedWidget *m_stack = nullptr;

    TitlePage   *m_titlePage   = nullptr;
    SortingPage *m_sortingPage = nullptr;
    SortingHatPage *m_sortingHatPage = nullptr;
    StoryPage   *m_storyPage   = nullptr;
    BrewingPage *m_brewingPage = nullptr;
    DialogPage  *m_dialogPage  = nullptr;

    // 聊天模块
    ChatListPage *m_chatListPage = nullptr;
    ChatDialog   *m_chatDialog   = nullptr;

    // 菜单与任务弹窗
    MenuDialog   *m_menuDialog   = nullptr;
    TaskDialog   *m_taskDialog   = nullptr;
};

#endif // MAINWINDOW_H