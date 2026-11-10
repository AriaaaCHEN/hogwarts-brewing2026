#ifndef MENUDIALOG_H
#define MENUDIALOG_H

#include <QDialog>

class MenuDialog : public QDialog
{
    Q_OBJECT
public:
    explicit MenuDialog(QWidget *parent = nullptr);

signals:
    void resumeClicked();       // 继续游戏
    void saveClicked();         // 保存游戏
    void newGameClicked();      // 新游戏
    void backToTitleClicked();  // 返回标题
    void exitClicked();         // 退出
};

#endif // MENUDIALOG_H