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
    void introFinished();

private slots:
    void onContinueClicked();

private:
    QString loadStoryText() const;
    void updateLayout();

private:
    QLabel *textLabel = nullptr;
    QPushButton *continueBtn = nullptr;

    // 标记剧情数据是否成功加载
    bool m_storyLoaded = false;
};

#endif // SORTINGHATPAGE_H