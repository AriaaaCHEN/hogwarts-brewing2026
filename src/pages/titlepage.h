#ifndef TITLEPAGE_H
#define TITLEPAGE_H

#include <QWidget>

class QLabel;
class QPushButton;

class TitlePage : public QWidget
{
    Q_OBJECT

public:
    explicit TitlePage(QWidget *parent = nullptr);

    // 刷新继续游戏按钮状态
    void refreshContinueState();

signals:
    void startClicked();
    void continueClicked();
    void introClicked();
    void exitClicked();

private:
    // 根据固定的 1280x720 页面尺寸更新控件位置
    void updateLayout();

private:
    QLabel *titleLabel = nullptr;

    QPushButton *startBtn = nullptr;
    QPushButton *m_continueBtn = nullptr;
    QPushButton *introBtn = nullptr;
    QPushButton *exitBtn = nullptr;
};

#endif // TITLEPAGE_H