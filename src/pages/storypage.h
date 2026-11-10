#ifndef STORYPAGE_H
#define STORYPAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>

class StoryPage : public QWidget {
    Q_OBJECT
public:
    explicit StoryPage(QWidget *parent = nullptr);
    void setNode(const QString& nodeId);

signals:
    void continueClicked();

private:
    QLabel *m_speakerLabel;
    QLabel *m_textLabel;
    QPushButton *m_continueBtn;

    // 👇 新增：用来记录当前剧情节点和正在播放第几句
    QString m_currentNodeId;
    QStringList m_currentLines;
    int m_currentLineIndex = 0; 
};

#endif // STORYPAGE_H