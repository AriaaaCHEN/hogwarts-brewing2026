#ifndef MENUDIALOG_H
#define MENUDIALOG_H

#include <QDialog>
#include <QPushButton>
#include <QLabel>

class MenuDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MenuDialog(QWidget *parent = nullptr);

signals:
    void saveClicked();
    void settingsClicked();
    void resumeClicked();
    void exitClicked();

private:
    QLabel *m_titleLabel;

    QPushButton *m_saveButton;
    QPushButton *m_settingsButton;
    QPushButton *m_resumeButton;
    QPushButton *m_exitButton;
};

#endif // MENUDIALOG_H