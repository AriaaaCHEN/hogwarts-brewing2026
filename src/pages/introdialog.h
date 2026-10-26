#ifndef INTRODIALOG_H
#define INTRODIALOG_H
#include <QDialog>

class IntroDialog : public QDialog {
    Q_OBJECT
public:
    explicit IntroDialog(QWidget *parent = nullptr);
};
#endif