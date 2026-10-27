#ifndef DIALOGPAGE_H
#define DIALOGPAGE_H
#include <QWidget>
#include <QString> // 加上这个，防报错

class DialogPage : public QWidget {
    Q_OBJECT
public:
    explicit DialogPage(QWidget *parent = nullptr);
    void setCharacter(const QString& charId); // 确保只有这一行
};
#endif