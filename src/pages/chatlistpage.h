#ifndef CHATLISTPAGE_H
#define CHATLISTPAGE_H

#include <QDialog>
#include <QString>
#include <QList>

class QLabel;
class QPushButton;

class ChatListPage : public QDialog
{
    Q_OBJECT

public:
    explicit ChatListPage(QWidget *parent = nullptr);

    // 重新加载并刷新按钮列表
    void refreshList();

signals:
    void characterSelected(const QString& charId);
    void requestBack();

private:
    QLabel *m_backgroundLabel;
    QLabel *m_emptyLabel = nullptr;
    QList<QPushButton*> m_dynamicButtons;

    void clearDynamicButtons();
};

#endif // CHATLISTPAGE_H