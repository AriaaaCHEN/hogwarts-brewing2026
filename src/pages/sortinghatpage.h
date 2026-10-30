#ifndef SORTINGHATPAGE_H
#define SORTINGHATPAGE_H

#include <QWidget>
#include <QString>

class QLabel;
class QPushButton;

class SortingHatPage : public QWidget
{
    Q_OBJECT

public:
    explicit SortingHatPage(QWidget *parent = nullptr);

signals:
    // 通知主窗口：分院剧情结束，可以切换到答题页面
    void introFinished();

private slots:
    // 点击继续按钮
    void onContinueClicked();

private:
    // 从 Qt 资源文件读取分院剧情
    QString loadStoryText() const;

    // 根据固定的 1280x720 页面尺寸更新控件位置
    void updateLayout();

private:
    QLabel *textLabel = nullptr;
    QPushButton *continueBtn = nullptr;
};

#endif // SORTINGHATPAGE_H