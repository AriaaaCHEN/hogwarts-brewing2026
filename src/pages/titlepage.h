#ifndef TITLEPAGE_H
#define TITLEPAGE_H
#include <QWidget>
class QPushButton;

class TitlePage : public QWidget {
    Q_OBJECT
public:
    explicit TitlePage(QWidget *parent = nullptr);
    void refreshContinueState();

signals:
    void startClicked();
    void continueClicked();
    void introClicked();
    void exitClicked();

private:
    QPushButton *m_continueBtn = nullptr;
};
#endif