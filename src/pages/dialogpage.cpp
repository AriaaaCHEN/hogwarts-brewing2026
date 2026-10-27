#include "dialogpage.h"
#include <QDebug>

DialogPage::DialogPage(QWidget *parent) : QWidget(parent) {}

void DialogPage::setCharacter(const QString& charId) {
    qDebug() << "正在加载闲聊角色:" << charId;
}