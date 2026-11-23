#include "introdialog.h"

#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QKeyEvent>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QGuiApplication>
#include <QFont>
#include <QFrame>

// 自定义背景面板，负责绘制 Cover 背景图
class IntroBackgroundPanel : public QWidget
{
public:
    explicit IntroBackgroundPanel(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        backgroundPixmap.load(
            ":/images/assets/images/reference/ref_introduction_v1.png"
            );
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);

        QPainter painter(this);

        if (backgroundPixmap.isNull()) {
            painter.fillRect(rect(), QColor("#F5EBD2"));
            return;
        }

        // 等比放大，确保图片覆盖整个面板
        QPixmap scaledPixmap = backgroundPixmap.scaled(
            size(),
            Qt::KeepAspectRatioByExpanding,
            Qt::SmoothTransformation
            );

        // 居中裁切
        int x = (scaledPixmap.width() - width()) / 2;
        int y = (scaledPixmap.height() - height()) / 2;

        QRect sourceRect(
            x,
            y,
            width(),
            height()
            );

        painter.drawPixmap(rect(), scaledPixmap, sourceRect);
    }

private:
    QPixmap backgroundPixmap;
};


// ================= IntroDialog =================

IntroDialog::IntroDialog(QWidget *parent)
    : QDialog(parent),
    titleLabel(nullptr),
    textEdit(nullptr),
    closeBtn(nullptr)
{
    // 窗口属性
    setWindowTitle("游戏简介");
    setFixedSize(1280, 720);
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setModal(true);

    // 屏幕居中
    QScreen *screen = QGuiApplication::primaryScreen();
    if (screen) {
        QRect screenRect = screen->availableGeometry();
        move(screenRect.center().x() - width() / 2, screenRect.center().y() - height() / 2);
    }

    // 半透明遮罩
    QWidget *maskWidget = new QWidget(this);
    maskWidget->setGeometry(0, 0, 1280, 720);
    maskWidget->setStyleSheet("background-color: rgba(0, 0, 0, 153);");

    // 中央背景面板 (尺寸 900x580)
    IntroBackgroundPanel *panel = new IntroBackgroundPanel(this);
    panel->setGeometry(190, 70, 920, 580);

    // ==========================================
    // 删除了自带的“游戏简介” QLabel 标题（因为原图顶部已经有了）
    // ==========================================

    // ================= 正文 =================
    textEdit = new QTextEdit(panel);
    
    // 【核心调整】把文字框缩小并往下挪，躲开顶部的美术字和底部的美术框
    // 坐标：x=120, y=120, 宽=660, 高=360
    textEdit->setGeometry(120, 180, 720, 250);
    
    textEdit->setReadOnly(true);
    textEdit->setFrameShape(QFrame::NoFrame);
    textEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QFont contentFont("Microsoft YaHei", 16);
    textEdit->setFont(contentFont);

    // 让文字背景透明，直接显示原图的羊皮纸质感
    textEdit->setStyleSheet(
        "QTextEdit {"
        "    background: transparent;"
        "    border: none;"
        "    color: #3B2B1F;" // 深棕色文字
        "    padding: 5px;"
        "}"
        "QScrollBar:vertical {"
        "    width: 8px;"
        "    background: transparent;"
        "}"
        "QScrollBar::handle:vertical {"
        "    background: rgba(80, 60, 40, 120);"
        "    border-radius: 4px;"
        "}"
        "QScrollBar::add-line:vertical,"
        "QScrollBar::sub-line:vertical {"
        "    height: 0px;"
        "}"
        );

    // 文字内容（稍微精简了一下排版）
    textEdit->setPlainText(
        "一、世界观与目标\n"
        "《霍格沃茨：魔药试炼》讲述了一名刚入学的一年级新生"
        "在霍格沃茨魔法学校学习魔药制作的故事。分院之后，"
        "海格将带你第一次进入魔药教室。你需要完成不同的魔药任务，"
        "逐渐掌握魔药制作技巧，结识新的朋友，度过属于自己的一年级。\n\n"

        "二、操作说明\n"
        "1. 点击原料按钮，将材料放入坩埚槽位。\n"
        "2. 使用 + / - 按钮调节材料剂量。\n"
        "3. 根据任务要求完成搅拌操作。\n"
        "4. 点击“开始熬制”，等待倒计时结束并查看制作结果。\n\n"

        "三、温馨提示\n"
        "不同的魔药有不同的材料、剂量和制作要求，请仔细阅读任务提示。"
        "制作失败也不用担心，可以重新尝试。祝你在霍格沃茨度过愉快的一年级！"
        );

    // ================= 关闭按钮 =================
    // 【核心调整】把按钮改成完全透明，移动到原图右下角“关闭”文字的上面
    // 面板宽 900，高 580。原图关闭按钮大概在 x=780, y=520 的位置
    closeBtn = new QPushButton(panel);
    closeBtn->setGeometry(795, 505, 125, 40); // 悬浮在原图的关闭框上
    closeBtn->setCursor(Qt::PointingHandCursor);

    // 透明样式，鼠标悬停时有微光提示
    closeBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: transparent;"
        "    border: none;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(255, 255, 255, 50);"
        "    border-radius: 10px;"
        "}"
    );

    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void IntroDialog::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        accept();
        return;
    }
    QDialog::keyPressEvent(event);
}