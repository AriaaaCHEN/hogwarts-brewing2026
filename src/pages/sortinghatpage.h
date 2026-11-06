#ifndef SORTINGHATPAGE_H
#define SORTINGHATPAGE_H

#include <QWidget>
#include <QString>

class QLabel;
class QPushButton;
class QCloseEvent;

class SortingHatPage : public QWidget
{
    Q_OBJECT

public:
    explicit SortingHatPage(QWidget *parent = nullptr);

signals:
    void introFinished();
    void requestClose();

private slots:
    void onContinueClicked();

private:
    QString loadStoryText() const;
    void updateLayout();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QLabel *textLabel = nullptr;
    QPushButton *continueBtn = nullptr;

    // 标记剧情数据是否成功加载
    bool m_storyLoaded = false;
};

#endif // SORTINGHATPAGE_H