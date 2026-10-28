
#ifndef TITLEPAGE_H
#define TITLEPAGE_H

#include <QWidget>

class QLabel;
class QPushButton;
class QResizeEvent;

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

protected:
    // 页面大小变化时，重新计算控件位置
    void resizeEvent(QResizeEvent *event) override;

private:
    // 动态更新所有控件的位置
    void updateLayout();

private:
    QLabel *titleLabel = nullptr;

    QPushButton *startBtn = nullptr;
    QPushButton *m_continueBtn = nullptr;
    QPushButton *introBtn = nullptr;
    QPushButton *exitBtn = nullptr;
};

#endif // TITLEPAGE_H
