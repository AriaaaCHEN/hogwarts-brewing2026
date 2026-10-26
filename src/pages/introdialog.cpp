#include "introdialog.h"
#include <QTextEdit>
#include <QPushButton>

// 注意这里必须是 QDialog，不能是 QWidget
IntroDialog::IntroDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("游戏简介");
    setFixedSize(600, 400); 

    QTextEdit *textEdit = new QTextEdit(this);
    textEdit->setGeometry(20, 20, 560, 300);
    textEdit->setReadOnly(true);
    textEdit->setStyleSheet("background-color: #F5EBD2; color: #333; font-size: 14px;");
    
    textEdit->setPlainText(
        "《霍格沃茨：魔药试炼》\n\n"
        "你是刚入学的一年级新生。分院之后，海格带你第一次进魔药教室。\n"
        "做对药水、交到朋友、熬完一年级。\n\n"
        "【操作说明】\n"
        "1. 点击原料填入槽位。\n"
        "2. 使用 + / - 按钮调节剂量。\n"
        "3. 点“开始熬制”等待倒计时结束。\n\n"
        "做错不要紧，倒了重来。祝你度过愉快的一年级！"
    );

    QPushButton *closeBtn = new QPushButton("关闭", this);
    closeBtn->setGeometry(250, 340, 100, 40);
    closeBtn->setStyleSheet("background-color: #1B4D3E; color: white; font-size: 16px; border-radius: 5px;");
    
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}