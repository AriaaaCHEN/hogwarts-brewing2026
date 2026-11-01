#include "storypage.h"
#include <QFont>

StoryPage::StoryPage(QWidget *parent) : QWidget(parent) {
    // 设置羊皮纸背景色
    this->setStyleSheet("background-color: #F5EBD2;");

    // 1. 说话人标签（放在偏左下的位置）
    m_speakerLabel = new QLabel(this);
    m_speakerLabel->setGeometry(100, 380, 300, 40);
    QFont speakerFont("Microsoft YaHei", 20, QFont::Bold);
    m_speakerLabel->setFont(speakerFont);
    m_speakerLabel->setStyleSheet("color: #1B4D3E;");

    // 2. 剧情文本标签（说话人下方）
    m_textLabel = new QLabel(this);
    m_textLabel->setGeometry(100, 430, 1080, 150);
    QFont textFont("Microsoft YaHei", 18);
    m_textLabel->setFont(textFont);
    m_textLabel->setStyleSheet("color: #333333;");
    m_textLabel->setWordWrap(true); // 允许文本自动换行
    m_textLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    // 3. “继续”按钮（右下角）
    m_continueBtn = new QPushButton("继续", this);
    m_continueBtn->setGeometry(1000, 620, 150, 50);
    QFont btnFont("Microsoft YaHei", 16);
    m_continueBtn->setFont(btnFont);
    m_continueBtn->setStyleSheet("background-color: #1B4D3E; color: white; border-radius: 10px;");

    // 连接按钮点击信号
    connect(m_continueBtn, &QPushButton::clicked, this, &StoryPage::continueClicked);
}

void StoryPage::setNode(const QString& nodeId) {
    // 目前先用写死的文本测试，等后续有时间再把 D 的 story.json 读取逻辑接进来
    if (nodeId == "hagrid_end_tutorial") {
        m_speakerLabel->setText("海格");
        m_textLabel->setText("“哦！你就是新来的那个。来，我给你念念这些都是啥——别碰那个，烫！\n（你顺利完成了新手教程，海格看起来非常高兴。）”");
    }
    else if (nodeId == "hermione_unlock") {
        m_speakerLabel->setText("赫敏");
        m_textLabel->setText("“你走路不看路的吗？……等等，你是新生？你刚做完斯内普的任务？他居然没扣你分？”\n（她自我介绍是赫敏，嘟囔着要请你去喝杯黄油啤酒。）”");
    }
    else if (nodeId == "house_friend_unlock") {
        m_speakerLabel->setText("学院同学");
        m_textLabel->setText("“听说那个斯莱特林昨天做坏了三瓶药水，被扣了五分。你看，稳一点没坏处。”\n（你赢得了同学们的认可。）”");
    }
    else {
        // 兜底文本
        m_speakerLabel->setText("旁白");
        m_textLabel->setText("剧情节点加载中：" + nodeId);
    }
}