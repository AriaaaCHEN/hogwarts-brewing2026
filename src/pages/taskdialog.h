#ifndef TASKDIALOG_H
#define TASKDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QWidget>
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

    // 按当前文字内容重新计算内容标签高度（不使用布局管理器）
    void relayoutInfoLabel();

private:
    QLabel *m_titleLabel;
    QLabel *m_infoLabel;
    QScrollArea *m_infoScroll;
    QWidget *m_infoContent;

    QPushButton *m_resumeButton;
};

#endif // TASKDIALOG_H