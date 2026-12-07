# D 后续更新说明

> **这份文档是什么**：2026-12-07 核查（《D交付文档与仓库现状核查清单.md》，逐条"原文 → 实际 → 建议"见该文件第 2~7 节）之后的勘误、确认与决策记录汇总。
> **维护约定**：`D第一周交付说明.md`、`D第二期交付说明.md` **保持原始版本**，只作为对应交付快照（`cb2ed89` / `bd94993`）的历史记录，不再修改。两份说明中已失效的口径，以本文件第一节的勘误表为准；之后所有补充、确认、决策都记录在本文档里。
> 核查基准：main 分支，HEAD `dbaf07a`（2026-12-07）。

---

## 一、勘误速查：两份交付说明中已失效的口径

阅读 `D第一周交付说明.md` / `D第二期交付说明.md` 时请对照下表，"当前实际"均以 main 为准：

| # | 主题（出处） | 交付说明原文 | 当前实际（main） |
|---|---|---|---|
| 1 | 分支状态（第二期开头） | 第一期 PR 尚未合并，需先合一期再合二期 | `cb2ed89`、`bd94993` 均已并入 main，各 0 个未合并提交；`origin/D第二周-角色补充` 未合并 |
| 2 | 剧情节点数 | 43（一期）/ 49（二期） | **23**。`sorting_result_*`、`sorting_pick_*`、`brew_*`、`task2_shrink/done/rival_*`、`house_first_*`、`unlock_hint_house`、`task1_done`、`hagrid_teach_stir`、`hagrid_stir_stop` 已删（`239eed1`、`07d1b3f`） |
| 3 | 配方结构 | `dose` + `min`/`max`、`stir` 次数 3/4/5/7 | v2：`ingredients {id, slotIndex, minDose, maxDose}`；`stirSteps [{afterSlot, times}]`，四款 **0/1/2/1**；顶层 `tasks`、`color`；旧字段全部不存在。第一期 JSON 放进当前代码会因缺 `slotIndex` 被 gamedata 全部丢弃（0 配方可用） |
| 4 | 配方 / 原料 id | `forgetting_potion`；`asphodel_root` | `forgetfulness_potion`；`daffodil_root`（改名记录见第二期 〇-3，以代码为准） |
| 5 | 熬制秒数 | 5 / 10 / 15 / 20 秒 | **正式数值 3/5/8/10 秒**（已确认，见第三节）：`brewSeconds` 5/10/15/20 为配置基数，代码 `qMax(3, (brewSeconds + 1) / 2)` 取半即设计意图 |
| 6 | 搅拌机制 | 熬制倒计时中计数、加料期按钮锁定、按钮文字显示"搅拌（2/5）" | 加料期可点、**熬制期锁定**（`isBrewing` 时直接返回）；进度显示在顶部信息栏（"搅拌中：槽位 N 已搅拌 x/y 下（累计 z 下）"）；舒缓配方点搅拌只弹提示"这个配方不需要搅拌，直接点「熬制」就好"，不判错、不计数 |
| 7 | 失败提示 | 原料 / 剂量 / 顺序 / 搅拌四句分类提示，按序报第一个错 | **未实现**。仅一条通用提示"熬制失败！请检查材料、槽位、剂量和搅拌步骤"（brewingpage.cpp）；剂量超范围仅将数字标红 |
| 8 | characters.json | 赫敏 + 学院同学（`house_friend`）各 9 句 openers，含 `avatar` 字段 | **4 角色（harry / hermione / ron / draco）× 3 句**，无 `avatar`、无 `house_friend`（`2582fc4` 重写）；AI 聊天已接入火山方舟接口，persona 作 system prompt、openers 随机开场 |
| 9 | 分院结果 / 劝说话术 | `sorting_result` 四套、`sorting_pick` 四套，按"学院 + 后缀"取节点播放 | **未入 main**：结果页统一文案与四套劝说话术硬编码在 `sortingpage.cpp`；后缀规则仅 `sorting_done_{g,s,r,h}` 一组实际生效（mainwindow.cpp 读取） |
| 10 | 章节播放顺序 | 任务一播 `task1_done`；任务二播 `task2_done_1..3` / `unlock_hint_house` / `house_first_*` | 实际路由：任务一完成 → `hermione_meet_1..4` → `unlock_hint_hermione` → `task2_open`；任务二完成 → **直接 `ending_1..4` → `ending_credit`** → 退出 |
| 11 | 素材命名 | 伸缩魔药成品建议 `potion_orange.png`；原料按 id 命名 | 成品实际为 `potion_shrinking_solution.png`；原料图标文件名与 id 不完全一致：艾草 → `ingredient_mugwort.png`、豪猪刺 → `ingredient_porcupine_quills.png`（复数）、水仙根 → `ingredient_daffodil_root_powder.png`，代码在 brewingpage.cpp 做映射 |
| 12 | 验收声明 | 43/49 节点、9 句 × 2 人、JSON 与 loadAll 兼容 | 仅对交付快照成立；main 实测：23 节点、4 角色 × 3 句、台词最长 22 字、`{top_house}` 0 处 |

分院 5 题替换（第二期 〇-2）、v2 结构与 id 变更记录（〇-3）、`sorting_done_*` 四套确认台词、分院帽 4 句引入等条目**仍然成立**，无需勘误。

---

## 二、保持修订的两份文档

与冻结的交付说明不同，这两份是"活文档"，修订已保留在工作区：

- **README.md**：运行说明加 config.ini 配置步骤（不配则聊天走本地兜底/失败提示）；项目结构补全（三大核心模块、11 个页面类、`DialogPage` 标注为未使用空壳、素材子目录）；进度从"第一周"更新为当前状态并全部勾选；窗口尺寸口径改为"全屏 1280×720 + 竖版弹窗（480×800 / 450×597 / 500×786）"。
- **D第二期答辩故事亮点清单.md**：删原亮点 5"伸缩魔药台词"（依赖已删节点），重排为 8 条连续编号；逐条改到对 main 成立（口令式教学、失败双层、分院体验、一次轻哼、JSON 化数字、AI 聊天已接入、结局闭环、差异化范围）；演示动线按新编号重排，注明 AI 演示需先配 config.ini。

---

## 三、已确认事项

**熬制倒计时 3/5/8/10 秒为正式设计值，非调试遗留**（2026-12-07 确认）。后续如需调整时长，改 `recipes.json` 的 `brewSeconds` 配置基数即可——实际倒计时约为基数一半、向上取整、最低 3 秒。

---

## 四、垃圾文件清理（已完成）

根目录三个误提交文件已 `git rm`：

| 文件 | 来源判断（详见核查清单第 7 节） |
|---|---|
| `how --stat 25a7a7f` | 20,944 字节的 `src/mainwindow.cpp` 彩色 diff 误存文件（`bde2c4d` → `df6ac74`，即 `25a7a7f` 版本），文件名是 `git show --stat 25a7a7f` 命令尾巴被当成重定向目标的特征，随提交 `b98dbbc` 误入库 |
| `git` | 0 字节，重定向目标误建的空文件（随 `7f02750` 入库） |
| `FETCH_HEAD` | 0 字节，同上；与 `.git/FETCH_HEAD` 同名但无关 |

均为纯残留，无代码引用、无保密内容，普通提交删除即可，无需改写历史。

---

## 五、决策记录（2026-12-07，按仓库实际状态定案）

以下事项均按 main 当前实际状态处置，不再等组内另行讨论：

1. **分院四套结果台词：不恢复**。main 现状即定论——结果页维持硬编码统一文案（`sortingpage.cpp`）；`sorting_result_*` 台词仅保留在 `origin/D第二周交付` 分支备查。亮点清单已按此口径修订（亮点 3 讲"统一结果文案 + 自选学院 + 四套确认台词"）。
2. **其余被删节点：不恢复**。`239eed1` / `07d1b3f` 的删除即最终状态（被删节点从写入起未被代码接线）；main 已在其后稳定迭代 80+ 提交，收尾阶段不再开功能口子。
3. **`house_friend` / 学院同学：不保留**。以 main 四人设（harry / hermione / ron / draco）AI 聊天为最终方案。
4. **`avatar` 字段 / 结果文案迁 JSON：不做**。与第 1、3 项绑定，均按现状关闭。
5. **`how --stat 25a7a7f` 原始生成命令：关闭**。文件已删除，仅复盘时需问提交者，不影响任何使用。

如后续组内推翻某项决策（例如答辩前决定恢复四套结果台词），在本文档追加记录并注明日期，不回改两份交付说明。

---

## 六、提交与推送记录

```powershell
# 1. 文档（两份交付说明已恢复原样、无改动，不进提交）
git add README.md D第二期答辩故事亮点清单.md D交付文档与仓库现状核查清单.md D后续更新说明.md
git commit -m "docs: 新增核查清单与后续更新说明，修订 README 与答辩亮点清单至当前 main 口径"

# 2. 垃圾文件清理（git rm 已暂存）
git commit -m "chore: 清理误提交的临时文件 how --stat 25a7a7f / git / FETCH_HEAD"

# 3. 推送
git push origin main
```
