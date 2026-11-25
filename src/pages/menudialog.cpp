#include "menudialog.h"
#include <QFont>
#include <QPushButton>
#include <QPainter>
#include <QPixmap>

// ================= 自定义背景绘制类 =================
class MenuBackground : public QWidget {
public:
    explicit MenuBackground(QWidget *parent = nullptr) : QWidget(parent) {
        // 加载 C 提供的最新菜单背景图
        bg.load(":/assets/images/reference/ref_menu_with_buttons.png");
    }
protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        if (bg.isNull()) {
            painter.fillRect(rect(), QColor("#F5EBD2"));
            return;
        }
        // 铺满整个弹窗
        painter.drawPixmap(rect(), bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }
private:
    QPixmap bg;
};

// ================= MenuDialog =================

MenuDialog::MenuDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("游戏菜单");
    
    // 👇 1. 尺寸改成竖版，贴合图片比例 (1089x1444 约等于 1:1.32)
    setFixedSize(450, 597); 

    // 去掉系统边框，让背景图圆角完美展示
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    // 2. 铺满背景图
    MenuBackground *bgWidget = new MenuBackground(this);
    bgWidget->setGeometry(0, 0, width(), height());
    bgWidget->lower();

    // ================= 四个隐形按钮 =================
    // 因为背景图上已经画好了字，我们只需要放透明的按钮盖上去即可。
    // 坐标需要根据 450x597 的窗口微调，大致均匀分布在中间。
    
    QFont btnFont("Microsoft YaHei", 16, QFont::Bold);
    QString btnStyle =
        "QPushButton { background-color: transparent; border: none; }"
        "QPushButton:hover { background-color: rgba(255, 255, 255, 40); border-radius: 8px; }";

    // 1. 继续游戏 (盖在图片第一个按钮上)
    QPushButton *resumeBtn = new QPushButton("", this);
    resumeBtn->setGeometry(110, 160, 230, 45);
    resumeBtn->setFont(btnFont);
    resumeBtn->setStyleSheet(btnStyle);
    resumeBtn->setCursor(Qt::PointingHandCursor);
    connect(resumeBtn, &QPushButton::clicked, this, &MenuDialog::resumeClicked);

    // 2. 保存游戏 (盖在图片第二个按钮上)
    QPushButton *saveBtn = new QPushButton("", this);
    saveBtn->setGeometry(110, 230, 230, 45);
    saveBtn->setFont(btnFont);
    saveBtn->setStyleSheet(btnStyle);
    saveBtn->setCursor(Qt::PointingHandCursor);
    connect(saveBtn, &QPushButton::clicked, this, &MenuDialog::saveClicked);

    // 3. 返回首页 (盖在图片第三个按钮上)
    QPushButton *backBtn = new QPushButton("", this);
    backBtn->setGeometry(110, 305, 230, 45);
    backBtn->setFont(btnFont);
    backBtn->setStyleSheet(btnStyle);
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, &MenuDialog::backToTitleClicked);

    // 4. 退出游戏 (盖在图片第四个按钮上)
    QPushButton *exitBtn = new QPushButton("", this);
    exitBtn->setGeometry(110, 375, 230, 45);
    exitBtn->setFont(btnFont);
    exitBtn->setStyleSheet(btnStyle);
    exitBtn->setCursor(Qt::PointingHandCursor);
    connect(exitBtn, &QPushButton::clicked, this, &MenuDialog::exitClicked);
}