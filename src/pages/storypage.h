#ifndef STORYPAGE_H
#define STORYPAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>

class StoryPage : public QWidget {
    Q_OBJECT

public:
    explicit StoryPage(QWidget *parent = nullptr);

    // 主窗口调用这个函数来更新剧情文本
    void setNode(const QString& nodeId);

signals:
    // 玩家点击“继续”时发出的信号，通知主窗口切页
    void continueClicked();

private:
    QLabel *m_speakerLabel;
    QLabel *m_textLabel;
    QPushButton *m_continueBtn;
};

#endif // STORYPAGE_H