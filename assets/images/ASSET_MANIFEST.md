# ASSET_MANIFEST — Hogwarts Brewing

> 第二阶段美术素材清单。共 36 张 PNG，文件按原始图像逐字节复制并按用途重命名；未进行裁切、缩放、调色、去字或重绘。

## 目录结构与数量

| 目录 | 数量 | 用途 |
|---|---:|---|
| `backgrounds/` | 8 | 游戏页面背景 |
| `chat/` | 5 | 手机聊天列表及角色聊天界面 |
| `dialogs/` | 2 | 弹窗背景 |
| `effects/source/` | 3 | 成功、失败及魔法特效原始图 |
| `ingredients/` | 7 | 七种魔药原料图标 |
| `potions/` | 5 | 四种成品药水及失败药水 |
| `reference/` | 6 | 含文字效果参考图、旧版参考及概念图 |
| **合计** | **36** | |

## 文件明细

| 文件 | 尺寸（px） | 图像模式 / Alpha | 当前用途与接入状态 |
|---|---:|---|---|
| `backgrounds/bg_brewing_main.png` | 1621 × 970 | RGBA / 有 Alpha | 现有代码引用（酿造页；通过旧资源 URI 兼容） |
| `backgrounds/bg_game_introduction.png` | 1672 × 941 | RGBA / 有 Alpha | 现有代码引用（简介页；原代码 URI 有拼写/路径异常，提供兼容 alias） |
| `backgrounds/bg_home_title.png` | 1672 × 941 | RGBA / 有 Alpha | 现有代码引用（首页） |
| `backgrounds/bg_sorting_hat_dialog.png` | 1672 × 941 | RGBA / 有 Alpha | 待对应页面接入后使用；已注册新资源路径 |
| `backgrounds/bg_sorting_quiz.png` | 1641 × 959 | RGBA / 有 Alpha | 待对应页面接入后使用；已注册新资源路径 |
| `backgrounds/bg_sorting_result.png` | 1639 × 960 | RGBA / 有 Alpha | 待对应页面接入后使用；已注册新资源路径 |
| `backgrounds/bg_story_scene_01.png` | 1672 × 941 | RGBA / 有 Alpha | 待对应页面接入后使用；已注册新资源路径 |
| `backgrounds/bg_story_scene_02.png` | 1672 × 941 | RGBA / 有 Alpha | 待对应页面接入后使用；已注册新资源路径 |
| `chat/bg_chat_draco.png` | 941 × 1670 | RGBA / 有 Alpha | 现有代码引用（德拉科聊天；通过旧资源 URI 兼容） |
| `chat/bg_chat_harry.png` | 941 × 1672 | RGBA / 有 Alpha | 现有代码引用（哈利聊天；通过旧资源 URI 兼容） |
| `chat/bg_chat_hermione.png` | 941 × 1671 | RGBA / 有 Alpha | 现有代码引用（赫敏聊天；通过旧资源 URI 兼容） |
| `chat/bg_chat_list_phone.png` | 942 × 1670 | RGBA / 有 Alpha | 现有代码引用（聊天列表；通过旧资源 URI 兼容） |
| `chat/bg_chat_ron.png` | 941 × 1671 | RGBA / 有 Alpha | 现有代码引用（罗恩聊天；通过旧资源 URI 兼容） |
| `dialogs/dialog_menu_bg.png` | 1089 × 1444 | RGBA / 有 Alpha | 弹窗背景候选；已注册新资源路径，需由页面代码接入 |
| `dialogs/dialog_task_bg.png` | 1000 × 1573 | RGBA / 有 Alpha | 弹窗背景候选；已注册新资源路径，需由页面代码接入 |
| `effects/source/effect_failure_smoke_source.png` | 2048 × 2048 | RGB / 无 Alpha | 源素材归档；RGB 图像，当前不是可直接叠加的透明特效 |
| `effects/source/effect_magic_sparkle_source.png` | 1000 × 1000 | RGB / 无 Alpha | 源素材归档；RGB 图像，当前不是可直接叠加的透明特效 |
| `effects/source/effect_success_sparkle_source.png` | 2048 × 1463 | RGB / 无 Alpha | 源素材归档；RGB 图像，当前不是可直接叠加的透明特效 |
| `ingredients/ingredient_daffodil_root_powder.png` | 516 × 484 | RGBA / 有 Alpha | 已注册 Qt 资源；当前检索范围未确认具体页面引用 |
| `ingredients/ingredient_firefly_powder.png` | 465 × 536 | RGBA / 有 Alpha | 已注册 Qt 资源；当前检索范围未确认具体页面引用 |
| `ingredients/ingredient_mugwort.png` | 515 × 484 | RGBA / 有 Alpha | 已注册 Qt 资源；当前检索范围未确认具体页面引用 |
| `ingredients/ingredient_nettle.png` | 522 × 478 | RGBA / 有 Alpha | 已注册 Qt 资源；当前检索范围未确认具体页面引用 |
| `ingredients/ingredient_porcupine_quills.png` | 547 × 456 | RGBA / 有 Alpha | 已注册 Qt 资源；当前检索范围未确认具体页面引用 |
| `ingredients/ingredient_snake_fang.png` | 546 × 457 | RGBA / 有 Alpha | 已注册 Qt 资源；当前检索范围未确认具体页面引用 |
| `ingredients/ingredient_worm.png` | 550 × 453 | RGBA / 有 Alpha | 已注册 Qt 资源；当前检索范围未确认具体页面引用 |
| `potions/potion_calming_draught.png` | 1226 × 1283 | RGBA / 有 Alpha | 现有代码按配方 ID 加载 |
| `potions/potion_cure_for_boils.png` | 1226 × 1283 | RGBA / 有 Alpha | 现有代码按配方 ID 加载 |
| `potions/potion_failed.png` | 1226 × 1283 | RGBA / 有 Alpha | 现有代码加载失败药水图 |
| `potions/potion_forgetfulness.png` | 1226 × 1283 | RGBA / 有 Alpha | 现有代码按配方 ID 加载 |
| `potions/potion_shrinking_solution.png` | 1226 × 1283 | RGBA / 有 Alpha | 现有代码按配方 ID 加载 |
| `reference/ref_menu_with_buttons.png` | 1089 × 1444 | RGBA / 有 Alpha | 设计参考图；不作为运行时页面背景直接加载 |
| `reference/ref_sorting_hall_concept.png` | 1536 × 1024 | RGBA / 有 Alpha | 设计参考图；不作为运行时页面背景直接加载 |
| `reference/ref_sorting_hat_dialog_with_text.png` | 1672 × 941 | RGBA / 有 Alpha | 设计参考图；不作为运行时页面背景直接加载 |
| `reference/ref_sorting_result_legacy.png` | 1672 × 941 | RGBA / 有 Alpha | 设计参考图；不作为运行时页面背景直接加载 |
| `reference/ref_sorting_result_with_text.png` | 1639 × 960 | RGBA / 有 Alpha | 设计参考图；不作为运行时页面背景直接加载 |
| `reference/ref_sorting_test_concept.png` | 1641 × 959 | RGB / 无 Alpha | 设计参考图；不作为运行时页面背景直接加载 |

## Qt 资源路径策略

资源文件以 `assets.qrc` 的 `<qresource prefix="/">` 注册。新文件使用其实际目录对应的规范路径，例如 `:/assets/images/backgrounds/bg_brewing_main.png`。

为避免本次目录整理立即破坏现有页面代码，候选 `assets.qrc` 保留旧 URI 的兼容 alias：旧的 `reference/ref_*.png` 资源 URI 会映射到新的背景、聊天或参考文件。简介页还保留当前代码中出现的异常 URI `:/images/assets/images/reference/ref_introduction_v1.png`，以确保迁移期间不因该处路径不一致导致图片丢失。后续可由页面代码负责人统一改为规范 URI，再移除临时 alias。

## 已确认的现有代码引用

| 代码位置 | 旧 URI | 映射目标 |
|---|---|---|
| `src/pages/titlepage.cpp` | `:/assets/images/reference/ref_title_v1.png` | `backgrounds/bg_home_title.png` |
| `src/pages/introdialog.cpp` | `:/images/assets/images/reference/ref_introduction_v1.png` | `backgrounds/bg_game_introduction.png`（兼容 alias） |
| `src/pages/brewingpage.cpp` | `:/assets/images/reference/ref_brewing_v1.png` | `backgrounds/bg_brewing_main.png` |
| `src/pages/chatlistpage.cpp` | `:/assets/images/reference/ref_chat_list_v1.png` | `chat/bg_chat_list_phone.png` |
| `src/pages/chatdialog.cpp` | `:/assets/images/reference/ref_chat_{harry,hermione,ron,draco}_v1.png` | 对应 `chat/bg_chat_*.png` |
| `src/pages/brewingpage.cpp` | `:/assets/images/potions/potion_%1.png`、`potion_failed.png` | `potions/` 下同名文件 |

说明：上述代码引用以当前已检查的 `src/pages/*.cpp` 搜索结果为依据，不代表所有素材都已在游戏中接入。食材图标虽然已注册资源，但当前提供的检索结果尚未确认其页面加载代码。

## 特别注意

1. `effects/source/` 中三张特效图当前是 RGB 图像、没有 Alpha 通道；棋盘格可能已经烘焙进像素。它们只作为源图保存，不能直接视为透明叠加素材。
2. `reference/` 下含文字、按钮的图片仅用于视觉参考；页面文案和按钮应由 Qt 动态绘制，除非产品设计另有决定。
3. 新的分院、故事、弹窗等背景已归档并注册为新资源路径，但尚未据现有代码检索结果确认已接入对应页面。
4. 已弃用的旧版酿造背景（包含三个熬制时间选项）不在本次 36 张素材中。
5. 资源注册文件 `assets.qrc` 是供组员 A 审核的候选版本；本清单和候选文件并不代表已通过 Qt 编译、运行或视觉验收。
6. `ASSET_RENAME_MAP.csv` 另行保留原上传文件名、像素尺寸、图像模式、Alpha 通道信息和 SHA-256，供素材原样性核查。
