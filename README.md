# 霍格沃茨：魔药试炼 (Hogwarts Brewing)

基于 Qt 6.5.3 + C++17 + qmake 的魔药制作模拟游戏。

## 运行说明
1. 安装 Qt 6.5.3 (包含 MinGW 64-bit 编译器)。
2. 使用 Qt Creator 打开项目根目录下的 `hogwarts.pro` 文件。
3. 选择 Desktop Qt 6.5.3 套件。
4. 复制根目录的 `config.ini.example` 为 `config.ini`，放在可执行文件同目录，填入 `[api]` 段的 API Key 与接入点 ID（`config.ini` 已被 `.gitignore` 忽略，不会入库）。不配置时游戏可正常运行，聊天走本地兜底/失败提示。
5. 点击左下角绿色三角形运行（或按 `Ctrl + R`）。

## 项目结构
- `src/`：C++ 源代码
  - `mainwindow.cpp/.h`：主窗口与页面调度（独立窗口 hide/show 切换）、剧情节点路由、聊天 AI 调用
  - `gamedata.cpp/.h`：GameData 单例，读取配方/角色/任务，存档校验与版本迁移
  - `arkclient.cpp/.h`：火山方舟 OpenAI 兼容 API 客户端（WinHTTP 实现）
  - `pages/`：共 11 个页面与对话框类
    - 全屏页面（1280×720）：`TitlePage`（标题）、`SortingHatPage`（分院帽引入）、`SortingPage`（答题/结果/确认）、`StoryPage`（剧情）、`BrewingPage`（操作台）；`DialogPage` 为未使用的空壳类（仅 qDebug，无调用方，待删除）
    - 竖版/弹窗：`ChatListPage`（聊天列表 480×800）、`ChatDialog`（聊天详情 480×800）、`MenuDialog`（菜单 450×597）、`TaskDialog`（任务 500×786）、`IntroDialog`（游戏简介 1280×720 全屏遮罩）
- `assets/`：资源文件（经 `assets.qrc` 注册）
  - `data/`：JSON 配置（`recipes.json` 配方与任务 / `story.json` 分院题与剧情节点 / `characters.json` 聊天角色）
  - `images/`：图片素材，分 `backgrounds/ chat/ controls/ dialogs/ effects/ ingredients/ potions/ reference/` 八个子目录
- `config.ini.example`：聊天 API 配置模板（`[api]` url/key/model，`[chat]` historyLimit/fallbackOnError/restoreHistory）

## 当前进度
- [x] 主窗口框架（全屏页面 1280×720；弹窗为竖版固定尺寸：聊天列表/聊天详情 480×800、菜单 450×597、任务 500×786、简介 1280×720）
- [x] 页面路由跳转框架（独立窗口 hide/show 切换）
- [x] GameData 数据单例与 JSON 读取（配方/角色/任务由 GameData 读取，剧情与分院题由各页面分别读取）
- [x] 标题页与游戏简介弹窗
- [x] 分院答题/结果页/学院确认框 UI（题目从 `story.json` 读取，结果文案与四套劝说话术硬编码于 `sortingpage.cpp`）
- [x] 操作台熬制逻辑（4 槽位、7 原料、剂量加减、stirSteps 搅拌、倒计时/进度条、成功/失败结算）
- [x] 剧情节点接线（23 节点：分院 → 教程 → 任务一 → 撞赫敏 → 任务二 → 结局 → 制作名单）
- [x] 聊天 AI 接入（火山方舟 OpenAI 兼容 API，persona 作 system prompt、openers 随机开场，本地兜底可配）
- [x] 聊天列表/聊天详情（4 角色硬编码，聊天历史持久化）
- [x] 菜单/任务/游戏简介弹窗
- [x] 存档校验与版本迁移、退出确认
