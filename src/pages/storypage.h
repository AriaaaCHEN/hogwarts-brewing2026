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
};

#endif // STORYPAGE_H