#ifndef STORYPAGE_H
#define STORYPAGE_H
#include <QWidget>
class StoryPage : public QWidget {
    Q_OBJECT
public:
    explicit StoryPage(QWidget *parent = nullptr);
    void setNode(const QString& nodeId);
};
#endif