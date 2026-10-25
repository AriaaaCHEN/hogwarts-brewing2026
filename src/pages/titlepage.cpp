#include "titlepage.h"
#include <QPalette>

TitlePage::TitlePage(QWidget *parent) : QWidget(parent) {
    // 给它一个浅黄色的背景，证明你现在在标题页
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(245, 235, 210));
    setAutoFillBackground(true);
    setPalette(pal);
}