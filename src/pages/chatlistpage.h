
#ifndef CHATLISTPAGE_H
#define CHATLISTPAGE_H

#include <QDialog>
#include <QString>

class QLabel;
class QPushButton;

class ChatListPage : public QDialog
{
    Q_OBJECT

public:
    explicit ChatListPage(QWidget *parent = nullptr);

signals:
    void characterSelected(const QString& charId);
    void requestBack();

private:
    QLabel *m_backgroundLabel;

    QPushButton *m_harryButton;
    QPushButton *m_hermioneButton;
    QPushButton *m_ronButton;
    QPushButton *m_dracoButton;
    QPushButton *m_backButton;
};

#endif
