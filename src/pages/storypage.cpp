#include "storypage.h"
#include <QDebug>
StoryPage::StoryPage(QWidget *parent) : QWidget(parent) {}
void StoryPage::setNode(const QString& nodeId) {
    qDebug() << "正在加载剧情节点:" << nodeId;
    // 目前只有占位，等 D 的 story.json 解析写好后再实际渲染
}