# 《霍格沃茨：魔药试炼》美术素材与 Qt 接入清单

> **版本：** V3.0（第二阶段 36 张素材总清单）  
> **维护人：** C（美术素材生成、整理、规范和验收记录）  
> **素材根目录：** `assets/images/`  
> **适用分支：** `main`（PR #21：`feat(C): 第二期美术素材整理与资源注册` 合并后）  
> **更新日期：** 2026-11-11

本文件是交给 A、B 对接程序的素材说明。它不是单纯的图片目录，而是逐张说明：文件是什么、原图尺寸与透明通道是什么、应该出现在哪个页面、图中已经画了什么、哪些内容应由 Qt 控件负责、规范资源路径是什么，以及从目前运行截图能确认到什么程度。

**重要原则：** 文件已经进入仓库、已经写入 `assets.qrc`、已经被 C++ 页面加载、页面视觉验收通过，是四个不同状态。本清单将它们分开记录，不把“已经注册”写成“已经接入完成”。

---

## 1. 素材总览

| 目录 | 数量 | 主要用途 |
|---|---:|---|
| `backgrounds/` | 8 | 首页、简介、分院、剧情和魔药操作台背景 |
| `chat/` | 5 | 手机式聊天列表及四名角色的聊天详情背景 |
| `dialogs/` | 2 | 菜单、任务详情弹窗背景 |
| `effects/source/` | 3 | 成功、失败、魔法三种特效的原始源图 |
| `ingredients/` | 7 | 七种魔药原材料独立图标 |
| `potions/` | 5 | 四种成功药水及一种失败药水独立图标 |
| `reference/` | 6 | 含文字效果图、旧版方案和概念参考图，不作为默认运行时底图 |
| **合计** | **36** | **全部 36 张 PNG 均纳入本清单** |

### 状态标记

- **已注册：** PR #21 使用的 `assets.qrc` 版本已列出该资源；可通过规范 Qt URI 请求资源。
- **运行中可见：** 用户提供的当前运行截图中能看到该背景或素材。
- **已显示但需调整：** 图片已出现，但 Qt 控件与图片中预绘的元素重叠、错位或重复。
- **待接入：** 资源已经整理/注册，但当前运行截图仍是纯色底或未显示该图。
- **参考图：** 仅供设计对照，禁止直接作为可交互页面的最终背景，除非 A/B 明确决定整图烘焙使用。
- **源图/不可直接运行：** 当前文件缺少透明 Alpha，不能直接作为透明叠加特效。
- **待验收：** 必须在实际运行页面逐项核对位置、缩放、裁切、文字避让和点击区域。

---

## 2. Qt 资源路径规则

当前资源文件采用 `assets.qrc` 中的 `<qresource prefix="/">`。当 qrc 中注册项为：

```xml
<file>assets/images/backgrounds/bg_home_title.png</file>
```

对应的 Qt 资源 URI 为：

```cpp
QPixmap pixmap(":/assets/images/backgrounds/bg_home_title.png");
```

因此，**本清单每张图片的规范 URI 均为 `:/` + 仓库根目录相对路径**，例如：

`assets/images/chat/bg_chat_harry.png` → `:/assets/images/chat/bg_chat_harry.png`

### 2.1 兼容旧代码的 URI

为避免目录重整后旧 C++ 页面立刻失效，PR #21 使用的 qrc 同时保留了旧路径 alias。旧代码短期内可以继续引用下列 URI；新代码建议统一改用上面的规范 URI。

| 旧代码 URI | 实际映射到的新文件 |
|---|---|
| `:/assets/images/reference/ref_title_v1.png` | `backgrounds/bg_home_title.png` |
| `:/assets/images/reference/ref_introduction_v1.png` | `backgrounds/bg_game_introduction.png` |
| `:/images/assets/images/reference/ref_introduction_v1.png` | `backgrounds/bg_game_introduction.png`（兼容旧代码中的异常路径） |
| `:/assets/images/reference/ref_brewing_v1.png` | `backgrounds/bg_brewing_main.png` |
| `:/assets/images/reference/ref_chat_list_v1.png` | `chat/bg_chat_list_phone.png` |
| `:/assets/images/reference/ref_chat_harry_v1.png` | `chat/bg_chat_harry.png` |
| `:/assets/images/reference/ref_chat_hermione_v1.png` | `chat/bg_chat_hermione.png` |
| `:/assets/images/reference/ref_chat_ron_v1.png` | `chat/bg_chat_ron.png` |
| `:/assets/images/reference/ref_chat_draco_v1.png` | `chat/bg_chat_draco.png` |
| `:/assets/images/reference/ref_story_v1.png` | `backgrounds/bg_story_scene_01.png` |
| `:/assets/images/reference/ref_story_v2.png` | `backgrounds/bg_story_scene_02.png` |
| `:/assets/images/reference/ref_sorting_v1.png` | `reference/ref_sorting_result_legacy.png`（旧版分院效果参考，不是新分院底图） |

原料、药水文件名未更改，仍按 `ingredients/`、`potions/` 下的规范 URI 使用。后续 A 若统一修改 C++ 路径，需先确认新 URI 已编译进 qrc，再删除不再使用的 alias；不要在未确认前删兼容项。

---

## 3. 页面级接入总表

| 页面/弹窗 | 应使用文件 | 当前截图能确认的状态 | 本轮接入重点 |
|---|---|---|---|
| P1 游戏首页 | `backgrounds/bg_home_title.png` | **运行中可见，但需调整** | 背景图内含有预绘菜单按钮/文字布局；避免再叠一套不透明按钮造成英文/中文文字重影。交互仍应由 Qt 实现。 |
| P1.1 游戏简介 | `backgrounds/bg_game_introduction.png` | **运行中可见，但需调整** | 背景图已包含标题装饰和关闭按钮样式；动态简介正文由 Qt 放入羊皮纸区域，避免重复绘制标题。 |
| P2 分院帽引入 | `backgrounds/bg_sorting_hat_dialog.png` | **待接入**（截图仍为黑底文字页） | 使用无台词底图；引入台词、按钮文字由 Qt 绘制。带文字版只作参考。 |
| P2.1 分院测试 | `backgrounds/bg_sorting_quiz.png` | **待接入**（五道题截图仍为纯色底） | 五道题共用同一张底图；题干、四个选项文字由 Qt 动态更新。不要重复绘制图中已有的边框。 |
| P2.2 分院结果 | `backgrounds/bg_sorting_result.png` | **待接入**（当前截图仍为纯色底） | 背景负责羊皮纸和视觉布局；百分比、最高倾向学院及说明动态内容由 Qt 绘制。学院选择区需按底图位置布置透明点击控件。 |
| P3 剧情 | `backgrounds/bg_story_scene_01.png`、`bg_story_scene_02.png` | **待接入**（当前剧情截图仍为纯色底） | A/D 按 `story.json` 节点的 `bg` 字段约定映射场景；台词由 Qt 绘制，避免重复叠加同一角色立绘。 |
| P4 魔药熬制 | `backgrounds/bg_brewing_main.png` | **运行中可见，但需重点调整** | 背景内已有原料卡片、坩埚、槽位/按钮/进度装饰；当前截图可见 Qt 控件与背景装饰重叠。B 需确定静态装饰由图片承担、动态数量/状态由 Qt 承担。 |
| 菜单弹窗 | `dialogs/dialog_menu_bg.png` | **待接入**（截图仍为纯色弹窗） | 使用无按钮文字底图；保存、设置、返回、退出按钮使用 Qt 控件，保留真实点击和状态。含按钮文字版仅作参考。 |
| 任务详情弹窗 | `dialogs/dialog_task_bg.png` | **待接入**（截图仍为纯色弹窗） | 底图含“当前任务”标题装饰和底部“返回游戏”按钮样式；任务正文动态显示。不要重复绘制同样标题/按钮。 |
| 聊天列表 | `chat/bg_chat_list_phone.png` | **运行中可见，但需调整** | 手机框、列表卡片、头像/名称装饰和底部导航已在图中；Qt 应使用透明点击区域，不再叠红色/不透明列表块。 |
| 四名角色聊天详情 | `chat/bg_chat_harry.png`、`bg_chat_hermione.png`、`bg_chat_ron.png`、`bg_chat_draco.png` | **运行中可见，但需调整** | 角色头像/标题栏/输入栏装饰已在各自背景中；消息气泡和聊天记录动态绘制。输入框需透明覆盖在输入区域，避免重复画返回、表情和发送按钮。 |

---

## 4. 36 张图片逐张说明

### 4.1 页面背景（8 张）

这些是宽屏页面场景底图，不是独立控件。主游戏设计容器为 **1280×720**；保持图片比例，用 cover/居中裁切方式铺满，不可直接把非 16:9 图片强行拉伸。

| 文件路径 | 原图尺寸 / 图像模式 | 页面与用途 | 图中已绘制内容 / Qt 应负责的内容 | 规范 Qt URI | 当前状态 |
|---|---|---|---|---|---|
| `backgrounds/bg_home_title.png` | 1672×941；RGBA，有 Alpha | P1 首页主背景 | 图中是完整首页场景，并带有标题/菜单按钮的预绘视觉布局。Qt 仍负责开始、继续、简介、退出等真实交互；不要在预绘文字正上方再叠一套不透明按钮。 | `:/assets/images/backgrounds/bg_home_title.png` | **运行中可见；控件重叠待修**。截图中背景已经出现，但按钮/英文装饰与 Qt 中文控件互相覆盖。 |
| `backgrounds/bg_game_introduction.png` | 1672×941；RGBA，有 Alpha | P1.1 游戏简介背景 | 图中包含“游戏简介”标题装饰、羊皮纸说明区域和关闭按钮风格。Qt 负责动态正文；标题、关闭按钮采用图片还是控件需二选一，避免重复。 | `:/assets/images/backgrounds/bg_game_introduction.png` | **运行中可见；标题/控件需去重**。截图可见底图，但标题区域有重叠。 |
| `backgrounds/bg_sorting_hat_dialog.png` | 1672×941；RGBA，有 Alpha | P2 分院帽引入 | 分院帽、羊皮纸对话区和下方按钮区域的无台词背景。Qt 负责分院帽引入台词、按钮文字和点击事件；不要使用含文字版替代运行底图。 | `:/assets/images/backgrounds/bg_sorting_hat_dialog.png` | **待接入**。当前运行截图仍是黑底文字页面。 |
| `backgrounds/bg_sorting_quiz.png` | 1641×959；RGBA，有 Alpha | P2.1 五道分院测试题共用背景 | 图中包含“分院仪式”标题装饰、题干大框和四个选项框。五题共用此图；题目和选项文字由 Qt 动态填入框内，不能再画第二套框。 | `:/assets/images/backgrounds/bg_sorting_quiz.png` | **待接入**。当前五道题截图仍为纯色底和普通按钮。 |
| `backgrounds/bg_sorting_result.png` | 1639×960；RGBA，有 Alpha | P2.2 分院测试结果 | 无动态文字的结果底图，预留结果/说明/学院选择区域。百分比、最高倾向、分院帽解释等动态内容由 Qt 绘制；四学院选择控件需按底图布局设置透明点击区域。 | `:/assets/images/backgrounds/bg_sorting_result.png` | **待接入**。当前结果截图仍为纯色底，尚未看到该底图。 |
| `backgrounds/bg_story_scene_01.png` | 1672×941；RGBA，有 Alpha | P3 剧情场景方案一 | 剧情场景插画底图。若背景已包含人物立绘，不要再叠加同一人物的重复立绘；说话人、台词和继续按钮由 Qt/剧情数据控制。 | `:/assets/images/backgrounds/bg_story_scene_01.png` | **待接入**。需 A/D 把 `story.json` 的 `bg` 值映射到此文件。 |
| `backgrounds/bg_story_scene_02.png` | 1672×941；RGBA，有 Alpha | P3 剧情场景方案二 | 与场景一配套的另一版剧情背景，用于不同节点/场景切换；动态台词和按钮由 Qt 控制。 | `:/assets/images/backgrounds/bg_story_scene_02.png` | **待接入**。需 A/D 确认具体节点映射。 |
| `backgrounds/bg_brewing_main.png` | 1621×970；RGBA，有 Alpha | P4 魔药熬制主操作台 | 这是一张**复合式操作台底图**：画面中已经有七种原料卡片、桌面、四个放料槽、坩埚、熬制/搅拌按钮和进度条装饰；本次版本已删除右侧三个熬制时间控件。Qt 负责任务名、星级、实际剂量、槽位状态、倒计时/进度数值和按钮点击。应选择“图片负责静态外观、Qt 负责动态文字/透明点击区”，不要把同样的卡片/按钮再画一遍。 | `:/assets/images/backgrounds/bg_brewing_main.png` | **运行中可见；高优先级待修**。截图显示背景已载入，但卡片、槽位和操作按钮上方存在明显重复叠层。 |

### 4.2 聊天列表与角色聊天背景（5 张）

这组是竖屏手机式界面图，不是 1280×720 横屏背景。建议保持竖屏比例，在独立聊天窗口/手机容器内等比显示。

| 文件路径 | 原图尺寸 / 图像模式 | 页面与用途 | 图中已绘制内容 / Qt 应负责的内容 | 规范 Qt URI | 当前状态 |
|---|---|---|---|---|---|
| `chat/bg_chat_list_phone.png` | 942×1670；RGBA，有 Alpha | 好友/聊天列表页 | 图中已有手机外框、聊天标题、角色列表卡片、头像/名称布局和底部导航装饰。Qt 负责角色行点击、选中状态或确有必要的动态数据；列表内容如果已烘焙进图中，不应再叠加不透明卡片和重复名称。 | `:/assets/images/chat/bg_chat_list_phone.png` | **运行中可见；待去除重复覆盖层**。当前截图中的红色半透明点击块遮住了原有列表卡片，应改为透明点击区域。 |
| `chat/bg_chat_harry.png` | 941×1672；RGBA，有 Alpha | 哈利聊天详情页 | 图中包含哈利头像/姓名标题栏、羊皮纸聊天区域、底部输入栏与表情/发送装饰。Qt 负责消息气泡、消息记录、输入文字和发送行为；输入控件透明覆盖在空白输入区，不再重复绘制返回/表情/发送图形。 | `:/assets/images/chat/bg_chat_harry.png` | **运行中可见；待去重**。当前截图有额外返回框、发送按钮和输入框覆盖。 |
| `chat/bg_chat_hermione.png` | 941×1671；RGBA，有 Alpha | 赫敏聊天详情页 | 赫敏专属头像/标题栏与场景装饰；消息区域、动态台词和输入内容由 Qt 绘制。沿用哈利页的输入区和按钮对齐规则，但不要把哈利背景复用到赫敏。 | `:/assets/images/chat/bg_chat_hermione.png` | **运行中可见；待去重**。当前截图有额外返回/发送控件覆盖。 |
| `chat/bg_chat_ron.png` | 941×1671；RGBA，有 Alpha | 罗恩聊天详情页 | 罗恩专属头像/标题栏与红金学院氛围装饰；聊天记录、气泡和输入文字由 Qt 绘制。 | `:/assets/images/chat/bg_chat_ron.png` | **运行中可见；待去重**。当前截图有额外返回/发送控件覆盖。 |
| `chat/bg_chat_draco.png` | 941×1670；RGBA，有 Alpha | 德拉科聊天详情页 | 德拉科专属头像/标题栏与绿色学院氛围装饰；聊天记录、气泡和输入文字由 Qt 绘制。 | `:/assets/images/chat/bg_chat_draco.png` | **运行中可见；待去重**。当前截图有额外返回/发送控件覆盖。 |

### 4.3 弹窗背景（2 张）

任务文档要求菜单/任务/对话相关 QDialog 使用羊皮纸风格，并在 1280×720 容器内居中。当前实际归档的独立弹窗底图为菜单、任务两张；聊天列表和详情使用上一节的竖屏聊天背景，不等同于一张通用横屏聊天弹窗底图。

| 文件路径 | 原图尺寸 / 图像模式 | 弹窗与用途 | 图中已绘制内容 / Qt 应负责的内容 | 规范 Qt URI | 当前状态 |
|---|---|---|---|---|---|
| `dialogs/dialog_menu_bg.png` | 1089×1444；RGBA，有 Alpha | 游戏菜单弹窗 | 菜单羊皮纸、金色边框和“菜单”标题装饰；**不含四个按钮的最终可交互文字**。保存游戏、设置、返回游戏、退出游戏由 Qt 绘制真实 QPushButton，并提供点击/按下状态。`reference/ref_menu_with_buttons.png` 仅供按钮外观和间距参考。 | `:/assets/images/dialogs/dialog_menu_bg.png` | **待接入**。当前菜单弹窗仍是纯色底和普通绿色按钮。 |
| `dialogs/dialog_task_bg.png` | 1000×1573；RGBA，有 Alpha | 当前任务/任务详情弹窗 | 图中包含“当前任务”标题装饰和底部“返回游戏”按钮的美术样式；任务名称、药水/材料清单和当前进度是动态正文，由 Qt 绘制。底部按钮若使用图片热区，应加透明点击控件；若使用 Qt 按钮，则需覆盖/隐藏图片内按钮样式，不能画两套。 | `:/assets/images/dialogs/dialog_task_bg.png` | **待接入**。当前任务弹窗截图仍为纯色底，尚未使用此图。 |

### 4.4 特效源图（3 张）

**以下文件均为 RGB、无 Alpha 通道。** 预览中的棋盘格不能视为真正透明背景；图像像素中可能已经包含棋盘格。它们是保留原貌的源素材，不是可直接叠在游戏画面上的透明特效。不要直接将这三张图当成最终运行时素材。

| 文件路径 | 原图尺寸 / 图像模式 | 计划用途 | 当前问题 / 后续处理 | 规范 Qt URI | 当前状态 |
|---|---|---|---|---|---|
| `effects/source/effect_success_sparkle_source.png` | 2048×1463；RGB，无 Alpha | 药水成功时的金色光束、星点和粒子 | 需从源图制作真正透明的 PNG；再根据需要拆成粒子帧或用 Qt 粒子动画实现运动。源图保留不覆盖。 | `:/assets/images/effects/source/effect_success_sparkle_source.png` | **源图已归档/已注册；不可直接透明叠加**。 |
| `effects/source/effect_failure_smoke_source.png` | 2048×2048；RGB，无 Alpha | 药水失败时的灰黑烟雾 | 需去除背景并输出带 Alpha 的透明烟雾图；若做动画，另交付帧序列或 sprite sheet。 | `:/assets/images/effects/source/effect_failure_smoke_source.png` | **源图已归档/已注册；不可直接透明叠加**。 |
| `effects/source/effect_magic_sparkle_source.png` | 1000×1000；RGB，无 Alpha | 页面转场、魔法施放或学院选择时的金色星光 | 需去除背景并输出透明 PNG；确定动效方向、播放时长和是否循环。 | `:/assets/images/effects/source/effect_magic_sparkle_source.png` | **源图已归档/已注册；不可直接透明叠加**。 |

### 4.5 魔药原材料独立图标（7 张）

七张原材料均为 RGBA 图像并带 Alpha 通道，适合用作独立 `QLabel/QPixmap` 图标。具体显示宽高由 B 按原料卡片、槽位和 DPI 确认；保持等比缩放，不要把小图强行拉伸到相同宽高比例。

| 文件路径 | 原图尺寸 / 图像模式 | 中文名称 | 使用页面/用途 | 规范 Qt URI | 当前状态 |
|---|---|---|---|---|---|
| `ingredients/ingredient_daffodil_root_powder.png` | 516×484；RGBA，有 Alpha | 水仙根粉 | P4 原料卡片/材料槽位；配方要求时显示图标。 | `:/assets/images/ingredients/ingredient_daffodil_root_powder.png` | **已注册；单独控件显示待 B 核验**。 |
| `ingredients/ingredient_firefly_powder.png` | 465×536；RGBA，有 Alpha | 萤火虫粉 | P4 原料卡片/材料槽位；新手教程舒缓宁神药剂任务会用到。 | `:/assets/images/ingredients/ingredient_firefly_powder.png` | **已注册；单独控件显示待 B 核验**。 |
| `ingredients/ingredient_mugwort.png` | 515×484；RGBA，有 Alpha | 艾草 | P4 原料卡片/材料槽位；作为独立原料保留，不与水仙根粉混用。 | `:/assets/images/ingredients/ingredient_mugwort.png` | **已注册；单独控件显示待 B 核验**。 |
| `ingredients/ingredient_nettle.png` | 522×478；RGBA，有 Alpha | 荨麻 | P4 原料卡片/材料槽位；按 recipes 配方用量显示。 | `:/assets/images/ingredients/ingredient_nettle.png` | **已注册；单独控件显示待 B 核验**。 |
| `ingredients/ingredient_porcupine_quills.png` | 547×456；RGBA，有 Alpha | 豪猪刺 | P4 原料卡片/材料槽位；按 recipes 配方用量显示。 | `:/assets/images/ingredients/ingredient_porcupine_quills.png` | **已注册；单独控件显示待 B 核验**。 |
| `ingredients/ingredient_snake_fang.png` | 546×457；RGBA，有 Alpha | 蛇牙 | P4 原料卡片/材料槽位；按 recipes 配方用量显示。 | `:/assets/images/ingredients/ingredient_snake_fang.png` | **已注册；单独控件显示待 B 核验**。 |
| `ingredients/ingredient_worm.png` | 550×453；RGBA，有 Alpha | 蠕虫 | P4 原料卡片/材料槽位；按 recipes 配方用量显示。 | `:/assets/images/ingredients/ingredient_worm.png` | **已注册；单独控件显示待 B 核验**。 |

**与 P4 背景的关系：** `bg_brewing_main.png` 本身已经绘有一排原料卡片。B 需要在以下两种方式中选一种，不能混用：

1. **复合底图方案（当前更省改动）：** 背景负责卡片和静态图标；Qt 只放透明点击区域、动态剂量/选中态和槽位数量文字。独立原料 PNG 暂作备用或用于需要单独展示的结果/提示区域。
2. **独立控件方案：** 使用独立原料 PNG 生成卡片；需要先从底图中移除/遮盖预绘卡片区域，或另做干净底图，再由 Qt 完整绘制卡片。不能把独立原料图再次叠到已经含有图标的卡片上。

### 4.6 成品药水与失败药水（5 张）

五张药水图均为 1226×1283、RGBA、有 Alpha。实际渲染应在结果展示区等比缩放；配方 ID 与文件名需由 B 对照 `assets/data/recipes.json` 确认。

| 文件路径 | 原图尺寸 / 图像模式 | 对应药水 | 使用页面/用途 | 规范 Qt URI | 当前状态 |
|---|---|---|---|---|---|
| `potions/potion_calming_draught.png` | 1226×1283；RGBA，有 Alpha | 舒缓宁神药剂（蓝色） | P4 熬制成功结果展示；新手教程第一瓶药水。 | `:/assets/images/potions/potion_calming_draught.png` | **已注册；代码存在按配方 ID 加载逻辑，需以成功结果页实测验收**。 |
| `potions/potion_cure_for_boils.png` | 1226×1283；RGBA，有 Alpha | 治疗疖子药水（绿色） | P4 熬制成功结果展示。 | `:/assets/images/potions/potion_cure_for_boils.png` | **已注册；需核对 recipes ID 与显示效果**。 |
| `potions/potion_forgetfulness.png` | 1226×1283；RGBA，有 Alpha | 遗忘药水（紫色） | P4 熬制成功结果展示。 | `:/assets/images/potions/potion_forgetfulness.png` | **已注册；需核对 recipes ID 与显示效果**。 |
| `potions/potion_shrinking_solution.png` | 1226×1283；RGBA，有 Alpha | 伸缩药水（橙红色） | P4 熬制成功结果展示。 | `:/assets/images/potions/potion_shrinking_solution.png` | **已注册；需核对 recipes ID 与显示效果**。 |
| `potions/potion_failed.png` | 1226×1283；RGBA，有 Alpha | 失败药水（灰黑色） | P4 熬制失败结果展示；与成功药水区分。 | `:/assets/images/potions/potion_failed.png` | **已注册；代码存在失败图加载逻辑，需实测透明边缘和结果布局**。 |

此前检查到的 `BrewingPage` 使用 `potion_%1.png` 按配方 ID 拼接成功药水路径，并单独加载 `potion_failed.png`。B 应确认 `recipes.json` 中的 ID 与上述文件名完全一致，避免路径拼接成功但实际找不到图片。

### 4.7 页面效果图与概念参考图（6 张）

本组的职责是帮助 A/B 对齐美术风格、控件外观和布局。它们不是可交互页面；含文字、按钮、百分比的整图不得默认作为最终运行底图，否则会出现重复文字、按钮无法点击或数据无法动态更新的问题。

| 文件路径 | 原图尺寸 / 图像模式 | 对应页面 | 参考用途 / 为什么不直接作为运行底图 | 规范 Qt URI | 当前状态 |
|---|---|---|---|---|---|
| `reference/ref_menu_with_buttons.png` | 1089×1444；RGBA，有 Alpha | 菜单弹窗 | 含保存/设置/返回/退出按钮文字的效果参考，用来对齐按钮尺寸与间距；运行时应优先使用 `dialogs/dialog_menu_bg.png`，按钮由 Qt 实现。 | `:/assets/images/reference/ref_menu_with_buttons.png` | **参考图，已注册；不建议作为可交互运行底图**。 |
| `reference/ref_sorting_hall_concept.png` | 1536×1024；RGBA，有 Alpha | 分院大厅/后续场景 | 魔法大厅/物件氛围概念图。当前没有确定的程序页面位置和功能，先保留供后续选用。 | `:/assets/images/reference/ref_sorting_hall_concept.png` | **概念参考；暂不接入**。 |
| `reference/ref_sorting_hat_dialog_with_text.png` | 1672×941；RGBA，有 Alpha | 分院帽引入 | 含静态台词和按钮文字的效果参考；正式运行应使用 `backgrounds/bg_sorting_hat_dialog.png`，台词和按钮文字交给 Qt。 | `:/assets/images/reference/ref_sorting_hat_dialog_with_text.png` | **参考图，已注册；不作为动态对话底图**。 |
| `reference/ref_sorting_result_legacy.png` | 1672×941；RGBA，有 Alpha | 旧版分院结果页 | 第一次生成的旧版结果视觉方案，仅作历史备选；当前优先使用 `backgrounds/bg_sorting_result.png`。 | `:/assets/images/reference/ref_sorting_result_legacy.png` | **旧版参考；不建议运行时加载**。 |
| `reference/ref_sorting_result_with_text.png` | 1639×960；RGBA，有 Alpha | 分院结果页 | 含动态百分比、学院倾向和说明文字的效果参考；分数、百分比、最高倾向学院必须由 Qt 根据本次答题结果生成。 | `:/assets/images/reference/ref_sorting_result_with_text.png` | **参考图，已注册；不作为动态结果底图**。 |
| `reference/ref_sorting_test_concept.png` | 1641×959；RGB，无 Alpha | 分院测试场景 | 分院测试氛围/物件布局概念参考，不是透明控件，也不取代 `backgrounds/bg_sorting_quiz.png`。 | `:/assets/images/reference/ref_sorting_test_concept.png` | **概念参考；暂不接入**。 |

---

## 5. 尺寸规格与缩放约定

### 5.1 主游戏背景

- 项目当前主游戏设计容器按 **1280×720** 理解。
- 第二期任务文档对分院大厅、测试题等宽屏背景提出 **1920×1080+、cover、不变形** 的目标。
- 本次 8 张横屏背景的实际宽度约为 **1621–1672 px**，低于任务文档提出的 1920×1080+ 源图规格；但它们大于 1280×720，按当前 1280×720 窗口显示时具备可用分辨率。若最终展示分辨率提升到 1920×1080 或更高，应安排高清放大/重绘，不要用拉伸代替。
- 背景推荐按比例 cover 后居中裁切；不得用 `setScaledContents(true)` 直接把比例不一致的图拉扁/拉长。

示意代码（具体控件尺寸由页面负责人确定）：

```cpp
QPixmap pixmap(":/assets/images/backgrounds/bg_sorting_quiz.png");
QPixmap scaled = pixmap.scaled(
    targetSize,
    Qt::KeepAspectRatioByExpanding,
    Qt::SmoothTransformation
);
const int x = (scaled.width()  - targetSize.width())  / 2;
const int y = (scaled.height() - targetSize.height()) / 2;
label->setPixmap(scaled.copy(x, y, targetSize.width(), targetSize.height()));
```

### 5.2 弹窗与手机聊天背景

- 菜单/任务弹窗图片为竖版画幅；按各自实际弹窗尺寸等比缩放，置于 1280×720 主容器中央，不应把图片直接拉伸成 1280×720。
- 聊天列表/详情是约 941×1670 的竖屏手机画幅，应保持竖屏比例显示；窗口大小可随布局变化，但不能把手机界面压成横屏。
- 透明 PNG 的 `RGBA / 有 Alpha` 表示文件包含 Alpha 通道，不等于每一圈边缘都一定无白边/黑边。最终仍需在实际深色和浅色背景上查看边缘效果。

### 5.3 独立图标

- 原料图标尺寸约 465–550 px，比例略有不同。按内容框等比缩放，使用 `Qt::KeepAspectRatio`。
- 药水图标为 1226×1283，适合缩放到结果展示位；不要按宽高分别拉伸。
- 三张特效源图无 Alpha，不能直接用作透明 QLabel 叠加；需要先制作透明正式版。

---

## 6. 图片背景与 Qt 控件的边界

这部分是避免当前运行截图中出现“背景已经有按钮/卡片，程序又画一遍”的关键规则。

| 页面 | 图片承担 | Qt 控件承担 | 不要这样做 |
|---|---|---|---|
| 首页 | 场景、标题/菜单按钮的美术布局 | 按钮真实点击、存档/退出逻辑 | 不要把不透明中文按钮直接压在图片中已有英文按钮文字上。 |
| 简介 | 标题装饰、羊皮纸、关闭按钮装饰 | 动态简介正文、关闭行为 | 不要同时显示图片标题和 Qt 标题两份。 |
| 分院帽引入 | 分院帽、对话羊皮纸和按钮框 | 实际引入台词、继续按钮文本与行为 | 不要使用带文字参考图作为动态台词背景。 |
| 分院测试 | 页面标题装饰、题干框、四个选项框 | 当前题目、四个选项文本、选项点击和进度 | 不要重画五套不同的背景；五道题共用一张底图。 |
| 分院结果 | 结果羊皮纸、装饰和学院视觉区域 | 百分比、最高倾向、解释文字、学院选择事件 | 不要把参考图里的静态百分比当作程序结果。 |
| 剧情 | 场景插画/环境 | `story.json` 台词、说话人、继续逻辑 | 不要对同一场景人物重复叠加立绘。 |
| 魔药台 | 桌面、坩埚、原料卡片和按钮的静态造型 | 剂量、选中状态、放料槽状态、任务/星级、进度和点击 | 不要让 Qt 再画一整套不透明卡片、槽位、按钮覆盖在底图上。 |
| 菜单弹窗 | 羊皮纸、边框、标题 | 四个可交互菜单按钮 | 不要用 `ref_menu_with_buttons.png` 替代运行底图并失去按钮真实点击。 |
| 任务弹窗 | 羊皮纸、标题装饰、返回按钮样式 | 任务名称、材料/剂量/步骤等动态正文 | 不要重复显示“当前任务”标题或两套返回按钮。 |
| 聊天列表 | 手机外框、列表卡片和导航装饰 | 行点击、选中逻辑；必要的动态状态 | 不要用红色/不透明控件遮住图片中已经画好的卡片与名称。 |
| 聊天详情 | 角色头像/标题栏、输入栏装饰 | 消息气泡、消息列表、输入文字和发送逻辑 | 不要重复绘制背景里已有的返回、头像、表情、发送装饰。 |

**实现原则：** 对已经烘焙进图片的按钮外观，使用透明 `QPushButton`/透明点击区域承接点击；对需要动态变化的文字，使用透明背景 `QLabel`；对聊天输入，使用透明或轻度半透明 `QLineEdit` 覆盖在输入槽位内。只有背景图没有提供外观时，才由 Qt 绘制完整按钮/卡片。

---

## 7. 第二期任务文档要求与当前素材差距

以下不是新增的 36 张图片，而是第二期 CD 任务文档中要求、但目前尚未包含在这 36 张 PNG 里的独立交付物。请不要误以为三张静态特效源图已经等于“动画和音效补全”。

| 任务文档要求 | 目前已有 | 仍需完成/确认 | 建议责任 |
|---|---|---|---|
| 成功、失败特效动画 | 1 张成功粒子源图、1 张失败烟雾源图 | 去背景并输出 Alpha 正式版；制作帧序列/sprite sheet，或由程序实现粒子运动。 | C 供透明素材/动画帧；A/B 接入播放逻辑 |
| 魔法特效 | 1 张金色魔法星光源图 | 去背景并输出 Alpha 正式版；明确用于分院、页面转场还是魔法反馈。 | C + A |
| 分院帽动画 | 分院帽静态场景底图 | 帽子摇摆/微动、星光环绕或嘴部动作的差分帧/动效方案。 | C 出素材方案；A 接入 |
| 坩埚冒泡增强 | 魔药台静态底图已有坩埚 | 气泡/蒸汽循环帧或粒子效果；需与熬制进度状态联动。 | C + B |
| 真实音效替换 beep | 当前 36 张图片中**没有音频文件**；此前 `assets/audio/` 目录为空 | 点按、倒药、搅拌、成功、失败、倒计时滴答至少六类音效；统一音量、时长和授权来源。 | C 提供音效；A/B 接入 |
| 角色表情差分 | 目前 36 张图中无独立表情差分 | 海格、赫敏、学院角色按任务文档补开心/严肃/惊讶等 2–3 个表情版本；与现有角色风格统一。 | C |
| 独立 UI 控件 | 当前部分控件已烘焙在背景图中 | 如要独立控件，需要单独提供搅拌按钮、倒计时条、药水槽位框、进度条，以及 hover/pressed 状态；否则由背景图承担外观、Qt 只做透明交互层。 | C 出图；B 定义尺寸/状态 |
| 对话 QDialog 背景/返回按钮 | 已有聊天列表和四张聊天详情竖屏背景；另有菜单、任务两张弹窗底图 | 若聊天模块实际采用独立 QDialog，而非手机竖屏页面，需要 A/B 确认是否还需要一张通用聊天弹窗底图/独立返回按钮图。当前 36 张里没有通用横屏聊天弹窗底图或独立返回按钮 PNG。 | A/B 确认需求；C 按需补图 |

### 7.1 规格差异提醒

第二期任务文档要求分院大厅底图、测试题底图达到 1920×1080+ 并支持 cover。当前 `bg_sorting_hat_dialog.png`、`bg_sorting_quiz.png`、`bg_sorting_result.png` 等宽屏图实际约 1639–1672×941–960；它们能用于当前 1280×720 画布，但**未达到任务文档写的 1920×1080+ 原图规格**。请 A/B 确认当前交付以 1280×720 运行效果为准，还是之后需要 C 再做高清版。

---

## 8. A / B / C 对接验收清单

### A（页面/资源接入负责人）

- [ ] 在 `main` 最新版本确认 `assets.qrc` 已包含 36 张图片的规范资源路径和旧 URI alias。
- [ ] 对新页面统一使用 `:/assets/images/...` 规范 URI；旧 URI 暂时保留，待所有 C++ 调用点迁移后再清理。
- [ ] 分院帽引入、分院测试、分院结果三个页面分别加载对应底图；五道题共用 `bg_sorting_quiz.png`。
- [ ] 为 `story.json` 中的 `bg` 字段建立与 `bg_story_scene_01/02` 的明确映射。
- [ ] 菜单和任务 QDialog 接入新底图；根据图片已包含的标题/返回按钮决定是否隐藏重复 Qt 控件。
- [ ] 每个资源加载失败时记录 `QPixmap::isNull()` 日志，避免静默显示黑底/纯色底。

### B（魔药台/控件负责人）

- [ ] 确定魔药台采用“复合底图 + 透明交互区”还是“干净底图 + 独立原料卡片”方案；当前截图存在明显重复叠层，必须二选一。
- [ ] 对七种原料独立图标确认是否实际由 QLabel 加载；若背景图已经包含原料卡片，不要再画第二套完整卡片。
- [ ] 对四个槽位、剂量加减、熬制/搅拌按钮、进度条，分别标出背景绘制部分和 Qt 动态部分。
- [ ] 对五种药水核对 `recipes.json` 的 ID 与文件名，并实测成功/失败结果显示、Alpha 边缘和缩放。
- [ ] 菜单/任务弹窗中保留真实按钮交互，同时避免图片内已有标题/返回按钮与控件重复。
- [ ] 聊天列表/详情使用透明点击层和透明输入控件；移除目前截图中覆盖在原图上的红色占位控件。

### C（美术素材维护）

- [ ] 保持 36 张原始素材文件不被二次压缩或随意重绘；若要处理特效，另存正式版，保留 `_source` 原图。
- [ ] 制作三张特效源图的透明版本，并确认棋盘格没有残留在像素里。
- [ ] 按第二期任务要求补充成功/失败特效、分院帽和坩埚蒸汽/气泡的动画素材或帧序列。
- [ ] 按需补齐海格、赫敏、学院角色的表情差分；先和 A/B 确认人物显示尺寸与统一命名。
- [ ] 若 B 决定不使用背景图中烘焙的控件外观，再补独立搅拌按钮、槽位框、进度条、倒计时条和 hover/pressed 状态。
- [ ] 提供点按、倒药、搅拌、成功、失败、倒计时滴答等音效，放入 `assets/audio/` 并补充独立音效清单。
- [ ] 每次文件路径或用途变化后同步更新本 `ASSET_MANIFEST.md`。

### D / A（剧情数据协作）

- [ ] 明确 `story.json` 每个节点的 `bg` 值使用 `scene_01` 还是 `scene_02`。
- [ ] 确认场景图已包含的人物/装饰，避免页面再叠加一份重复人物立绘。

---

## 9. 当前结论与验收口径

1. **36 张图片已经按目录整理并进入 PR #21 的交付范围；**本清单按 36 张素材的最终路径记录。
2. **规范 Qt URI 已按 `:/assets/images/...` 统一；**旧页面 URI 通过 qrc alias 兼容，后续可逐步迁移。
3. 目前从运行截图能确认首页、简介、魔药台和聊天页的部分背景已经显示，但都存在图片预绘元素与 Qt 控件重叠的问题；这些页面不能仅因“背景出现”就判定视觉验收通过。
4. 分院帽引入、分院测试、分院结果、剧情场景、菜单弹窗、任务弹窗在提供的当前截图中尚未显示对应新底图，应列为下一轮 A/B 接入重点。
5. 三张特效图片只有 RGB 源图、无 Alpha；七种原料和五种药水带 Alpha，但它们的最终显示尺寸、配方映射、透明边缘仍需运行验收。
6. 当前 36 张里没有独立音效、动画帧、角色表情差分、通用聊天弹窗底图或独立返回按钮 PNG；这些属于第二期后续补项，不能写成已完成。

**验收标准：** 每张图都要经过“资源 URI 可加载 → 页面显示位置正确 → 没有重复绘制 → 动态文字不被图片覆盖 → 交互区域可点击 → 缩放/裁切不变形 → 透明边缘正常”这七项检查，才可在本清单中标记为“已通过运行验收”。

---

## 10. 本清单依据

- 《霍格沃茨：魔药试炼》第二期 · CD 任务清单：用于确认分院大厅/测试题/弹窗的交付对象和规格，以及动画、音效、角色差分、UI 控件补项。
- 第一阶段 `ASSET_MANIFEST.md`：用于延续原料、药水、旧版页面参考图的用途约定。
- `ASSET_RENAME_MAP.csv`：用于确认 36 张图片的最终路径、原始像素尺寸、图像模式、Alpha 通道和 SHA-256。
- `assets_s2_candidate.qrc` / PR #21：用于确认规范 URI 和兼容 alias。
- 当前运行截图：用于记录背景是否已经显示，以及重复控件/纯色底等可见问题。
