#include "storypage.h"
#include <QFont>
#include <QVBoxLayout>

StoryPage::StoryPage(QWidget *parent) : QWidget(parent) {
    // 羊皮纸背景
    this->setStyleSheet("background-color: #F5EBD2;");
    
    // 1. 说话人标签
    m_speakerLabel = new QLabel(this);
    m_speakerLabel->setGeometry(150, 380, 300, 50);
    QFont speakerFont("Microsoft YaHei", 24, QFont::Bold);
    m_speakerLabel->setFont(speakerFont);
    m_speakerLabel->setStyleSheet("color: #1B4D3E;");

    // 2. 剧情文本标签
    m_textLabel = new QLabel(this);
    m_textLabel->setGeometry(150, 440, 980, 150);
    QFont textFont("Microsoft YaHei", 20);
    m_textLabel->setFont(textFont);
    m_textLabel->setStyleSheet("color: #333333; line-height: 1.5;");
    m_textLabel->setWordWrap(true);
    m_textLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    // 3. “继续”按钮
    m_continueBtn = new QPushButton("继续 →", this);
    m_continueBtn->setGeometry(1000, 620, 180, 60);
    QFont btnFont("Microsoft YaHei", 18, QFont::Bold);
    m_continueBtn->setFont(btnFont);
    m_continueBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #1B4D3E; color: white; border-radius: 10px;"
        "}"
        "QPushButton:hover { background-color: #2A623D; }"
    );
    m_continueBtn->setCursor(Qt::PointingHandCursor);
    
    connect(m_continueBtn, &QPushButton::clicked, this, &StoryPage::continueClicked);
}

void StoryPage::setNode(const QString& nodeId) {
    if (nodeId == "hagrid_end_tutorial") {
        m_speakerLabel->setText("海格");
        m_textLabel->setText("“哦！你就是新来的那个。来，我给你念念这些都是啥——别碰那个，烫！\n\n（你顺利完成了新手教程，海格的大手拍了拍你的肩膀，差点把你拍倒。）”");
    } 
    else if (nodeId == "hermione_unlock") {
        m_speakerLabel->setText("赫敏");
        m_textLabel->setText("“你走路不看路的吗？……等等，你是新生？你刚做完斯内普的任务？他居然没扣你分？”\n\n（她自我介绍叫赫敏，一边捡书一边嘟囔着要请你去喝杯黄油啤酒。）”");
    } 
    else if (nodeId == "house_friend_unlock") {
        m_speakerLabel->setText("学院同学");
        m_textLabel->setText("“听说那个斯莱特林昨天做坏了三瓶药水，被扣了五分。你看，稳一点没坏处。”\n\n（你赢得了同学们的认可，霍格沃茨的一年级生活还在继续。）”");
    } 
    else if (nodeId == "ending") {
        m_speakerLabel->setText("海格");
        m_textLabel->setText("“这是你自己做的第一瓶，我一直留着。下学期见。”\n\n（镜头拉远，城堡在夕阳里。你的霍格沃茨一年级，才刚刚开始。）”");
    }
    else {
        m_speakerLabel->setText("旁白");
        m_textLabel->setText("【剧情节点：" + nodeId + "】");
    }
}