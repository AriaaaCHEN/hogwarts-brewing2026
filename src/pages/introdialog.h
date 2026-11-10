#ifndef INTRODIALOG_H
#define INTRODIALOG_H

#include <QDialog>

class QLabel;
class QTextEdit;
class QPushButton;
class QKeyEvent;

class IntroDialog : public QDialog
{
    Q_OBJECT

public:
    explicit IntroDialog(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    QLabel *titleLabel;
    QTextEdit *textEdit;
    QPushButton *closeBtn;
};

#endif