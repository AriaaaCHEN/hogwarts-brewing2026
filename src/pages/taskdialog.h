#ifndef TASKDIALOG_H
#define TASKDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QString>

#include "../gamedata.h"

class TaskDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TaskDialog(QWidget *parent = nullptr);

    // 根据任务 ID 更新任务详情
    void updateTaskInfo(int taskId);

signals:
    void resumeClicked();

private:
    // 将材料 ID 转换为界面显示的中文名称
    QString materialDisplayName(const QString &materialId) const;

private:
    QLabel *m_titleLabel;
    QLabel *m_infoLabel;

    QPushButton *m_resumeButton;
};

#endif // TASKDIALOG_H