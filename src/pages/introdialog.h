#ifndef INTRODIALOG_H
#define INTRODIALOG_H
#include <QWidget>
class IntroDialog : public QWidget {
    Q_OBJECT
public:
    explicit IntroDialog(QWidget *parent = nullptr);
};
#endif