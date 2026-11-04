
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QCloseEvent>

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

class MainWindow : public QMainWindow
{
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

private:
    // 隐藏所有游戏页面
    void hideAllPages();

    // 六个独立游戏页面
    TitlePage *m_titlePage;
    SortingPage *m_sortingPage;
    SortingHatPage *m_sortingHatPage;
    StoryPage *m_storyPage;
    BrewingPage *m_brewingPage;
    DialogPage *m_dialogPage;

    // 弹窗
    ChatListPage *m_chatListPage;
    ChatDialog *m_chatDialog;
    MenuDialog *m_menuDialog;
    TaskDialog *m_taskDialog;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif
