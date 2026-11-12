#ifndef STORYPAGE_H
#define STORYPAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QStringList>

class StoryBackground; // 前置声明

class StoryPage : public QWidget {
    Q_OBJECT
public:
    explicit StoryPage(QWidget *parent = nullptr);
    void setNode(const QString& nodeId);

signals:
    void continueClicked();

private:
    QLabel *m_speakerLabel = nullptr;
    QLabel *m_textLabel = nullptr;
    QPushButton *m_continueBtn = nullptr;
    StoryBackground *m_bgWidget = nullptr;
    
    QString m_currentNodeId;
    QStringList m_currentLines;
    int m_currentLineIndex = 0; 
};

#endif // STORYPAGE_H