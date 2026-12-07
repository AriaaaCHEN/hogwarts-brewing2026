# D 交付文档 × 仓库现状核查清单

- 核查对象：`e:\霍格沃茨魔药试炼\hogwarts-brewing2026`（远端 `https://github.com/AriaaaCHEN/hogwarts-brewing2026.git`）
- 核查时间：2026-12-07
- 当前检出：`main`，HEAD `dbaf07a`（`feat: 调整结局过渡台词`），与 `origin/main` 同步，工作区干净
- 核查方式：读取工作区文件 + `git show <远端分支>:<路径>` 对照分支快照；未编译、未运行程序
- 已确认：三个 JSON 均可解析；main 剧情 23 节点、分院 5 题 × 4 选项；`origin/D第二周交付` 剧情 49 节点

## 结论（先看这里）

1. **新克隆默认在 `main`，它本身不是 D 的交付分支。** D 的三个远端分支都在，其中 `origin/D第一周交付`、`origin/D第二周交付` 已全部并入 main（各自 0 个提交未进 main），main 在它们之后又走了 126 / 83 个提交。
2. **三份 D 文档最后一次更新停在 `aa43850`**（对齐 A 配方标准 v2）。之后 main 连续删节点（`239eed1` 删 21 个，`07d1b3f` 删学院迎接/提示）、改角色（`2582fc4` 改为四人设）、补结局台词，文档均未同步。
3. **文档的核心数字已不成立**：49 节点 → main 实际 23；赫敏 + 学院同学（9 句 × 2）→ main 实际 4 个角色（3 句 × 4）；`house_friend`、`sorting_result_*`、`sorting_pick_*`、`brew_*`、`task2_*`、`house_first_*` 等节点在 main 已不存在，且代码从未读取/触发其中多数节点。
4. **数据格式已升级到 v2**：`stirSteps` / `slotIndex` / `minDose` / `maxDose` / 顶层 `tasks` / `color`。第一期说明里的 `dose`、`min`/`max`、`stir`、顶层 `minDose`/`maxDose`/`orderRequired` 已全部不存在；**把第一期 JSON 直接放到当前代码里，4 个配方会全部因 `slotIndex` 缺失被丢弃（0 配方可用）**。
5. **多条实现描述与代码不符**：四类失败提示不存在（只有一条通用提示）；熬制秒数在代码里减半（3/5/8/10）；搅拌进度不在按钮文字上；`sorting_result` / `sorting_pick` 文案硬编码在 `sortingpage`，并未从 JSON 播放。
6. **`how --stat 25a7a7f` 不是 `git show --stat` 的输出**，而是一次 `src/mainwindow.cpp` 彩色 diff 的误存文件，已随提交 `b98dbbc` 入库（详见第 7 节）。

建议处理顺序：先确认“权威数据以哪个提交/分支为准”（见 8.1），再按 **P0（会误导联调）→ P1（事实失效）→ P2（措辞/结构）** 修文档；不要按旧文档去恢复已删除节点，除非组内明确决定恢复。

---

## 1. 分支与提交状态

### 1.1 “第一期 PR 尚未合并进 main”已不成立（P0）

- **文档原文**：[D第二期交付说明.md](D第二期交付说明.md#L5) 写“第一期 PR（`D第一周交付` 分支）尚未合并进 main，本期分支基于它切出。请先合并第一期 PR，再合并本期”。
- **仓库实际**：`origin/D第一周交付`（`cb2ed89`）和 `origin/D第二周交付`（`bd94993`）都已是 `main` 的祖先，`git rev-list --left-right --count main...origin/D第一周交付` 为 `126 0`、`main...origin/D第二周交付` 为 `83 0`，即两个分支都没有“未进 main”的提交。
- **建议**：删除“先合并第一期”的整段操作说明，改为“本段为历史交付记录，两个分支已并入 main”；如需保留合并顺序，注明对应提交号和当前已合并的事实。

### 1.2 新克隆的默认分支不是 D 的交付分支（P0）

- **文档原文**：第二期多处把 `D第二周交付` 当作本期交付分支；第一期标题即“D 第一周交付”。
- **仓库实际**：新克隆默认检出 `main`；本地没有 D 的分支，只有远端分支：
  - `origin/D第一周交付` → `cb2ed89 D第一周交付：三个数据JSON与交付说明`
  - `origin/D第二周交付` → `bd94993 Merge branch 'main' into D第二周交付`（已含 main）
  - `origin/D第二周-角色补充` → `76acb3f 角色配置改为四人闲聊版本…`（**未并入 main**）
- **建议**：在文档开头写明“本交付对应的提交/分支”，并说明当前仓库默认分支是 main；不要假设读者打开仓库就在 D 分支上。

### 1.3 文档已落后于数据提交（P1）

- **文档原文**：第二期验收声称“49 个节点 + characters.json 9 句 × 2 人”（[L151](D第二期交付说明.md#L151)）；第一期声称“43 个剧情节点”（[L4](D第一周交付说明.md#L4)）。
- **仓库实际**：三份文档最后一次改动都在 `aa43850`；之后 `main` 上影响数据的提交有：`c11344f`、`239eed1`（删 21 个未引用节点）、`07d1b3f`（删学院迎接/提示）、`a0d1147`（补伸缩委托）、`4750e33`、`c2b6870`、`dbaf07a`、`2582fc4`（改四人设）。当前 main 为 23 节点。
- **建议**：每份文档顶部加“对应提交：`xxx`，之后已发生变更”的状态行；或统一改成“当前 main 口径”。

### 1.4 根目录存在三条误提交的临时文件（P1）

- **仓库实际**：`git ls-tree -r -l main` 显示 tracked 的 0 字节文件 `git`、`FETCH_HEAD`；另有 20,944 字节的 `how --stat 25a7a7f`。三者均在根目录（详见第 7 节）。
- **建议**：单独提交一次清理，`git rm "how --stat 25a7a7f" git FETCH_HEAD`；无需改写历史。

---

## 2. [D第一周交付说明.md](D第一周交付说明.md)

### 2.1 “43 个剧情节点”（P0）

- **文档原文**：`story.json`（分院 5 题 + 43 个剧情节点）（[L4](D第一周交付说明.md#L4)）；验收“43 个剧情节点 id 无重复”（[L133](D第一周交付说明.md#L133)）。
- **仓库实际**：
  - `origin/D第一周交付`：43 节点（成立）；
  - `origin/D第二周交付`：49 节点；
  - **main / 当前检出：23 节点**。
  - main 相对 49 节点版缺少：`sorting_result_g/s/r/h`、`sorting_pick_g/s/r/h`、`hagrid_teach_stir`、`hagrid_stir_stop`、`task1_done`、`task2_rival_glance`、`task2_shrink_1/2`、`task2_done_1/2/3`、`unlock_hint_house`、`house_first_g/s/r/h`、`brew_calm`、`brew_boil_cure`、`brew_forget`、`brew_shrinking`（共 26 个）。
- **建议**：第一期说明标注“历史快照，43 节点仅对应 `cb2ed89`”；另加一句“main 当前 23 节点，缺失节点见清单”，避免 A/B 按旧表接不存在的 id。

### 2.2 配方字段结构（P0）

- **文档原文**：`ingredients` 保留 `dose`，新增可选 `min`/`max`，`dose` 写浮动范围中值；建议 A 升级为 `DoseRange{min,max}`（[L14](D第一周交付说明.md#L14)、[L123](D第一周交付说明.md#L123)）。
- **仓库实际**：[recipes.json](assets/data/recipes.json) 采用 v2：`ingredients: [{id, slotIndex, minDose, maxDose}]`；`stir` 改为 `stirSteps: [{afterSlot, times}]`；新增顶层 `tasks`、`color`；`dose`、`min`、`max`、顶层 `minDose`/`maxDose`/`orderRequired` 全部不存在。当前 [gamedata.cpp](src/gamedata.cpp#L148-L212) 会校验 `slotIndex`，缺省 -1 直接判非法并丢弃配方——**第一期 JSON 放到当前代码会得到 0 个配方**。
- **建议**：把第一期第一节第 2、3 条和第七节第 1、2 条整体标为“已作废，v2 见第二期 〇-3”；不要保留 `DoseRange` 的升级请求。

### 2.3 配方 id：`forgetting_potion`（P1）

- **文档原文**：新增 `forgetting_potion`（遗忘魔药），B 的 `setupTask` 用这四个 id（[L13](D第一周交付说明.md#L13)）；第六节表格同为 `forgetting_potion`（[L113](D第一周交付说明.md#L113)）。
- **仓库实际**：[recipes.json](assets/data/recipes.json#L27) 与代码均使用 `forgetfulness_potion`；第二期 〇-3 已记录该改名。
- **建议**：第一期全文替换为 `forgetfulness_potion`，并注明“以第二期改名记录为准”。

### 2.4 原料 id：`asphodel_root`（P1）

- **文档原文**：水仙根粉 id 为 `asphodel_root`（[L69](D第一周交付说明.md#L69)），并建议 C 按此命名。
- **仓库实际**：配方/代码使用 `daffodil_root`（[recipes.json](assets/data/recipes.json#L45)、[brewingpage.cpp](src/pages/brewingpage.cpp#L87)）；素材文件为 `ingredient_daffodil_root_powder.png`（[assets.qrc](assets.qrc#L26)）；代码在 [brewingpage.cpp](src/pages/brewingpage.cpp#L1049-L1050) 把 `daffodil_root` 映射到 `_powder` 后缀。
- **建议**：替换 id，并在素材对照里写实际文件名 `ingredient_daffodil_root_powder.png`。

### 2.5 搅拌次数 3/4/5/7（P0）

- **文档原文**：第六节搅拌参数表为 3 / 4 / 5 / 7 下（[L109-L116](D第一周交付说明.md#L109-L116)）；第一节建议 `Recipe` 加 `int stirCount`（[L15](D第一周交付说明.md#L15)）。
- **仓库实际**：v2 用 `stirSteps`：舒缓无步骤（0）、疖子 `afterSlot 0 × 1`、遗忘 `afterSlot 1 × 2`、伸缩 `afterSlot 0 × 1`；判定在 [brewingpage.cpp](src/pages/brewingpage.cpp#L967-L978)。第二期 〇 已明确作废 3/4/5/7。
- **建议**：第一期第六节整表加“已作废”并指向第二期 〇；删除 `stirCount` 请求。

### 2.6 “`loadAll()` 还没读 story/characters”（P1）

- **文档原文**：`loadAll()` 现在就能读 recipes；story.json 和 characters.json 原来是空 `{}`，“你的 `loadAll()` 还没读这两个文件”（[L11-L17](D第一周交付说明.md#L11-L17)）。
- **仓库实际**：[gamedata.cpp](src/gamedata.cpp#L93-L281) 的 `loadAll()` 读 `recipes.json` + `tasks`，并调用 `loadCharacters()`（[L285-L305](src/gamedata.cpp#L285-L305)）；`story.json` 由分院答题页（[sortingpage.cpp](src/pages/sortingpage.cpp#L127-L168)）、剧情页（[storypage.cpp](src/pages/storypage.cpp#L181-L205)）、分院帽页（[sortinghatpage.cpp](src/pages/sortinghatpage.cpp#L116-L200)）分别读取。
- **建议**：改为“数据读取已分散到 GameData / SortingPage / StoryPage / SortingHatPage，`loadAll()` 不再负责 story”。

### 2.7 节点触发时机表（P0）

- **文档原文**：[L34-L44](D第一周交付说明.md#L34-L44) 给出 11 组节点触发建议，包括 `hagrid_teach_stir`、`hagrid_stir_stop`、`brew_*`、`fail_task1/2`、`task2_rival_glance`、`house_first_*`。
- **仓库实际**：全仓检索 `src/`，**代码从未引用**以下 id：`brew_calm`、`brew_boil_cure`、`brew_forget`、`brew_shrinking`、`sorting_pick_*`、`sorting_result_*`、`task2_shrink_*`、`task2_done_*`、`task2_rival_glance`、`house_first_*`、`unlock_hint_house`、`hagrid_teach_stir`、`hagrid_stir_stop`、`task1_done`。main 的 story.json 里也不存在这些节点。实际被引用的只有 `sorting_done_*`、`hagrid_intro_1/2`、`hagrid_tut_fail/done`、`task1_open`、`hermione_meet_1..4`、`unlock_hint_hermione`、`task2_open`、`fail_task1/2`、`ending_1..4`、`ending_credit`。
- **建议**：把表拆成“main 存在且被代码触发 / D第二周交付分支存在但代码未接 / 已删除”三栏；删除无法接线的行。

### 2.8 章节播放顺序（P0）

- **文档原文**：[L46-L56](D第一周交付说明.md#L46-L56) 的顺序包含 `task1_done`、`task2_rival_glance`、`task2_shrink_1/2`、`task2_done_1..3`、`unlock_hint_house`、`house_first_*`、`brew_*`。
- **仓库实际**：main 的路由在 [mainwindow.cpp](src/mainwindow.cpp#L284-L398)：
  1. 分院帽页 → 答题页（结果文案硬编码）→ 确认框（劝说话术硬编码）→ `sorting_done_{g/s/r/h}` → `hagrid_intro_1` → `hagrid_intro_2` → 操作台 0；
  2. 教程完成 → `hagrid_tut_done` → `task1_open` → 操作台 1；
  3. 任务一完成 → 直接 `hermione_meet_1`（**没有 `task1_done`**）→ `hermione_meet_2/3/4` → `unlock_hint_hermione` → `task2_open` → 操作台 2；
  4. 任务二完成 → 直接 `ending_1`（[L292-L296](src/mainwindow.cpp#L292-L296)，注释明确“学院同学那句已经删掉”）→ `ending_2/3/4` → `ending_credit` → 退出；**没有** `task2_done_*`、`unlock_hint_house`、`house_first_*`、伸缩魔药剧情节点。
- **建议**：按当前代码重写 2.4；如果答辩必须保留“伸缩魔药台词/学院角色解锁”，需要同时恢复节点并在 MainWindow 补路由（属功能变更，需组内确认）。

### 2.9 原料对照与素材命名（P1）

- **文档原文**：7 种原料（[L62-L72](D第一周交付说明.md#L62-L72)）；伸缩魔药“建议素材按颜色命名 `potion_orange.png`”。
- **仓库实际**：7 种图标确实存在，但文件名与文档 id 不完全一致：
  - `porcupine_quill` → `ingredient_porcupine_quills.png`
  - `wormwood`（艾草）→ `ingredient_mugwort.png`（代码在 [brewingpage.cpp](src/pages/brewingpage.cpp#L1045-L1046) 做映射）
  - `daffodil_root` → `ingredient_daffodil_root_powder.png`
  - 伸缩成品图为 `potion_shrinking_solution.png`，**没有** `potion_orange.png`（橙色由 `color: "orange"` 字段表达）
- **建议**：原料表同时列出“配方 id / 素材文件名 / 代码映射”，删掉 `potion_orange.png` 的建议或改为“实际名 `potion_shrinking_solution.png`”。

### 2.10 characters.json 结构与 house_friend（P0）

- **文档原文**：结构含 `id/name/avatar/intro/openers/persona`，`avatar` 为 C 的立绘文件名；学院角色用 `house_friend` 一个 id 占位，每角色 5 句开场白（[L80-L90](D第一周交付说明.md#L80-L90)）。
- **仓库实际（main）**：
  - [characters.json](assets/data/characters.json) 是 **4 个角色**：`harry` / `hermione` / `ron` / `draco`，**每人 3 句 openers**，有 `persona` 和 `intro`，**没有 `avatar` 字段，没有 `house_friend`**。
  - 聊天列表 [chatlistpage.cpp](src/pages/chatlistpage.cpp#L49-L52) 把 4 个角色写死在代码里；聊天窗口 [chatdialog.cpp](src/pages/chatdialog.cpp#L129-L132) 也按这 4 个 id 写死称呼/问候，再读 `characters.json` 的 `openers`。
  - `assets/images` 下**没有任何头像/立绘文件**；`bg_chat_*.png` 是整张聊天背景图，不是 `avatar`。
  - `origin/D第一周交付` / `origin/D第二周交付` 确实有 `avatar` 字段和 `house_friend`，但同样没有 `hermione.png` / `house_friend.png` 素材；`origin/D第二周-角色补充` 是 4 人设（openers 5/8/5/5），未并入 main。
- **建议**：按 main 改为“4 角色 × 3 句”，删除 `avatar`/`house_friend` 描述；若最终决定保留学院同学，需要补：素材、聊天列表项、`ChatDialog` 的 id 分支/背景、代码路由——属待确认项（8.2）。

### 2.11 四类失败提示与判定顺序（P0）

- **文档原文**：状态栏四句“原料放错了 / 剂量不对 / 顺序错了 / 搅拌次数不对”，判定顺序 原料 → 剂量 → 顺序 → 搅拌，报第一个错的（[L96-L103](D第一周交付说明.md#L96-L103)）。
- **仓库实际**：失败只显示一条通用文案：“熬制失败！请检查材料、槽位、剂量和搅拌步骤”（[brewingpage.cpp](src/pages/brewingpage.cpp#L747)）；没有任何按阶段区分的原因文案。剂量超范围只会把剂量数字标红（[L998-L1025](src/pages/brewingpage.cpp#L998-L1025)）；`checkRecipe()` 是整份配方匹配（[L924-L986](src/pages/brewingpage.cpp#L924-L986)），不是“按四阶段依次报错”。
- **建议**：把这一节改成“设计目标（未实现）”，或实现分阶段校验后再写“已实现”；不要把这些字符串当作 B 的现有文案。

### 2.12 熬制秒数（P1）

- **文档原文**：第六节熬制秒数 5 / 10 / 15 / 20 秒（[L109-L116](D第一周交付说明.md#L109-L116)）。
- **仓库实际**：`getBrewDuration()` 返回 `qMax(3, (brewSeconds + 1) / 2)`（[brewingpage.cpp](src/pages/brewingpage.cpp#L988-L994)），即实际倒计时为 **3 / 5 / 8 / 10 秒**。
- **建议**：已确认（2026-12-07）：3/5/8/10 秒即正式设计值，非调试遗留；文档按“配置基数 5/10/15/20 + 正式倒计时 3/5/8/10”双写，无需再改。

### 2.13 搅拌按钮与阶段锁定（P1）

- **文档原文**：按钮文字自带进度“搅拌（2/5）”；加料阶段按钮锁定，熬制期间点搅拌计数（[L15-L16](D第一周交付说明.md#L15-L16)、[L116](D第一周交付说明.md#L116)）。
- **仓库实际**：搅拌按钮文字为透明（[brewingpage.cpp](src/pages/brewingpage.cpp#L226-L233)）；进度显示在顶部信息栏“搅拌中：槽位 N 已搅拌 x/y 下（累计 z 下）”（[L550-L552](src/pages/brewingpage.cpp#L550-L552)）。阶段行为与第二期 〇-3 一致：**加料期可搅拌，熬制期锁定**（`if (isBrewing) return;`，[L488](src/pages/brewingpage.cpp#L488)），不是第一期写的“加料期锁定”。
- **建议**：以第二期 〇-3 为准；进度文案改成代码实际，删掉“搅拌（2/5）”。

### 2.14 验收对照（P1）

- **文档原文**：[L132-L134](D第一周交付说明.md#L132-L134) 声称 JSON 与 main 的 `loadAll()` 完全兼容、可直接读 4 个配方、43 节点无重复、台词 ≤25 字。
- **仓库实际**：
  - “直接读 4 个配方”只在 `cb2ed89` + 旧版 `gamedata` 的组合下成立；当前 `gamedata` 读第一期 JSON 会 0 配方。
  - 43 节点只在 D 第一期分支成立；main 23。
  - “台词 ≤25 字”对 main 的剧情 lines 成立（最长 22 字），但分院题目选项本身远超 25 字，不能算“台词”。
- **建议**：把验收拆成“对应提交 `cb2ed89` 的验收”和“当前 main 的验收”两栏。

### 2.15 群里待确认清单（P2）

- **文档原文**：第七节 5 条待确认（[L120-L126](D第一周交付说明.md#L120-L126)）。
- **仓库实际**：第 1、2 条已被 v2 的 `stirSteps` 与 `IngredientRule` 取代；第 3 条配方 id 已变（遗忘）；第 4 条素材名与上述差异一致；第 5 条“统一说魔药”成立。
- **建议**：整节标“已关闭/已由第二期取代”，只保留仍有效结论。

---

## 3. [D第二期交付说明.md](D第二期交付说明.md)

### 3.1 节点总数 43 → 49（P0）

- **文档原文**：节点总数 43 → 49（[L23](D第二期交付说明.md#L23)）；验收“49 个节点 + 9 句 × 2 人”（[L151](D第二期交付说明.md#L151)）。
- **仓库实际**：`origin/D第二周交付` 确为 49 节点；**main 已被后续提交删到 23 节点**（`239eed1` 删 21 个、`07d1b3f` 删学院迎接/提示等）。
- **建议**：写明“49 仅对应 `bd94993` 快照；main 当前 23”，并附删除提交号。

### 3.2 `sorting_result_*` 四套结果台词（P0）

- **文档原文**：`sorting_result` 拆四学院各一套，每套 3 句；`{top_house}` 全部替换（[L14](D第二期交付说明.md#L14)、[L105](D第二期交付说明.md#L105)、[L109](D第二期交付说明.md#L109)）。
- **仓库实际**：
  - main 的 story.json **没有** `sorting_result_*`（D第二周交付分支有，每套 3 句，且无 `{top_house}`）。
  - main 的结果页文案硬编码在 [sortingpage.cpp](src/pages/sortingpage.cpp#L284-L309)：百分比一行 + “帽子说：你的心里 X 占了最大一块，但帽子最看重的，永远是你自己的选择。”，**没有**四学院各自的特质首句。
  - `{top_house}` 在 main 与 D第二周交付分支均为 0 处；第一期分支有 2 处。
- **建议**：二选一——(a) 把四套结果文案迁回 JSON 并由 SortingPage 播放（代码改动）；(b) 文档改写成“结果文案硬编码在 sortingpage，A 不需要做后缀取节点”。不要继续声称结果页已数据驱动。

### 3.3 `sorting_done_*`（成立）

- **文档原文**：`sorting_done` 同步拆四套，每套 2 句（[L15](D第二期交付说明.md#L15)、[L107](D第二期交付说明.md#L107)）。
- **仓库实际**：main 的 story.json 有 4 套 × 2 句；`MainWindow` 按学院映射到 `sorting_done_g/s/r/h`（[mainwindow.cpp](src/mainwindow.cpp#L239-L251)），剧情页会正常读取。
- **建议**：保留，并注明“这是目前唯一真正按学院后缀被代码读取的节点组”。

### 3.4 `sorting_pick_*` 劝说话术（P0）

- **文档原文**：玩家点学院徽章时播放 `sorting_pick_{g/s/r/h}`（[L36](D第一周交付说明.md#L36)、[L140](D第二期交付说明.md#L140)）。
- **仓库实际**：main 的 story.json **没有** `sorting_pick_*`；三段劝说话术硬编码在 [sortingpage.cpp](src/pages/sortingpage.cpp#L316-L325)，由 `QDialog` 直接显示，从未走 StoryPage。
- **建议**：同 3.2，要么迁 JSON，要么文档改成“劝说话术在 sortingpage 硬编码”。

### 3.5 闲聊 5 → 9 句、两人（P0）

- **文档原文**：赫敏、学院角色各从 5 句扩到 9 句（[L16](D第二期交付说明.md#L16)、[L127-L132](D第二期交付说明.md#L127-L132)）。
- **仓库实际**：
  - main：[characters.json](assets/data/characters.json) 为 4 个角色（哈利/赫敏/罗恩/马尔福），**每人 3 句 openers**，没有 `house_friend`；`persona` 已由 `2582fc4` 重写为“只聊学校日常，不引用任何剧情事件”。
  - `origin/D第二周交付`：2 人 × 9 句（赫敏·格兰杰 / 学院同学），有 `avatar`。
  - `origin/D第二周-角色补充`：4 人，openers 分别 5/8/5/5，没有 `avatar`，未并入 main。
- **建议**：以 main 的 4 人设为准重写；删除“9 句 × 2 人”和“persona 未动”（main 的 persona 已改）。

### 3.6 搅拌标准 0/1/2/1（部分成立，P1）

- **文档原文**：[L31-L47](D第二期交付说明.md#L31-L47)：“舒缓 0 / 疖子 1 / 遗忘 2 / 伸缩 1”，并要求 `stir = 0` 时“一次都不能点搅拌按钮（点一下就错）”。
- **仓库实际**：`recipes.json` 的 `stirSteps` 与 0/1/2/1 一致；但舒缓配方 `stirSteps` 为空，玩家点搅拌时 [brewingpage.cpp](src/pages/brewingpage.cpp#L508-L513) 只提示“这个配方不需要搅拌，直接点「熬制」就好”，**不会判错、不计数**。
- **建议**：保留次数表，删掉“点一下就错”的判定提醒，改为“点搅拌只弹提示，不参与判定”。

### 3.7 分院 5 题替换（成立）

- **文档原文**：5 题整体替换为新五题，全部 4 选项，UI 若动态生成则无需改动（[L53-L65](D第二期交付说明.md#L53-L65)）。
- **仓库实际**：main 的 `sorting_quiz` 与文档表格一致（5 题 × 4 选项；第 1 题鹰 2、狮 0、蛇 1、獾 1；第 2~5 题各学院各 1）；[sortingpage.cpp](src/pages/sortingpage.cpp#L210-L236) 按选项数动态生成按钮，4 按钮兼容成立。
- **建议**：保留；可补一句“已核对动态按钮实现”。

### 3.8 v2 结构/id 变更/待确认项（基本成立，P2）

- **文档原文**：[L71-L93](D第二期交付说明.md#L71-L93) 记录 `stirSteps`、`ingredients {id, slotIndex, minDose, maxDose}`、顶层 `tasks`、`color`；`forgetting_potion → forgetfulness_potion`、`asphodel_root → daffodil_root`；并留了两个“待 A/B 确认”：顶层 `minDose/maxDose` 语义、搅拌按钮可用时机。
- **仓库实际**：结构、id 变更全部与 main 一致；顶层 `minDose/maxDose` 已不在 `recipes.json` 中（可视为已删除）；搅拌按钮实际为“加料期可点、熬制期锁定”（[L486-L513](src/pages/brewingpage.cpp#L486-L513)），与 〇-3 的期望一致。
- **建议**：把两个“待确认”改为“已确认/已删除”；补一句实际素材名 `ingredient_daffodil_root_powder.png`。

### 3.9 按学院后缀取节点的统一规则（P0）

- **文档原文**：`sorting_result_*`、`sorting_done_*`、`house_first_*` 三组都按“玩家学院 + 后缀”拼 id 取节点（[L101-L109](D第二期交付说明.md#L101-L109)）。
- **仓库实际**：只有 `sorting_done_*` 在代码里按后缀取；`sorting_result_*` 无数据、`house_first_*` 无数据且从未被引用。
- **建议**：缩小为“只有 sorting_done 组需要后缀规则”；其余两组标注“未实现/已删除”。

### 3.10 “main 的 story.json 是空的，A 硬编码”（P1）

- **文档原文**：[L111-L117](D第二期交付说明.md#L111-L117) 说 main 上 story.json 为空 `{}`，A 的分院逻辑硬编码，建议迁移。
- **仓库实际**：main 的 story.json 已有 23 节点；分院 5 题已由 [sortingpage.cpp](src/pages/sortingpage.cpp#L127-L168) 从 JSON 读取；剧情节点由 StoryPage 读取。**仍未迁移的是结果文案与劝说话术**（见 3.2/3.4）。
- **建议**：改成“quiz/nodes 已迁移；sorting_result / sorting_pick 仍硬编码”；补充 `bg` 字段实际未被读取（见 6.5）。

### 3.11 分院帽 4 句引入（P2）

- **文档原文**：进测试前先播 `sorting_start` 4 句（帽子开口 → 安抚 → 交代答题 → 提醒），播完再进答题页（[L119-L121](D第二期交付说明.md#L119-L121)）。
- **仓库实际**：数据有 4 句；[sortinghatpage.cpp](src/pages/sortinghatpage.cpp#L166-L179) 把 4 句用换行拼成一个 QLabel **一次性显示**，只有一个“戴上分院帽”按钮，不是逐句播放（[L74](src/pages/sortinghatpage.cpp#L74)）。
- **建议**：把“播”改成“一次性显示 4 句，点击按钮进入答题”；若要逐句，需要改 UI。

### 3.12 节点播放顺序（P0）

- **文档原文**：[L136-L142](D第二期交付说明.md#L136-L142)：分院段 `sorting_start → 答5题 → sorting_result_{最高分} → sorting_pick_{所点} → sorting_done_{确认}`；其余章节“与第一期 2.4 一致”。
- **仓库实际**：分院段实际是“sorting_start（4 句同屏）→ 答题（结果文案硬编码）→ 确认框（劝说话术硬编码）→ sorting_done_{确认学院}”；没有 `sorting_result` / `sorting_pick` 节点。其余章节见 2.8（任务一直接赫敏、任务二直接结局、无 task2_done/unlock_hint_house/house_first/brew_*）。
- **建议**：按 2.8 的实际流程重写；删掉“其余与第一期一致”，因为第一期 2.4 也不成立。

### 3.13 第二期验收对照（P0）

- **文档原文**：[L148-L153](D第二期交付说明.md#L148-L153)：story.json 全量可被 A 读取；49 节点 + 9 句 × 2；`{top_house}` 0 处；台词 ≤25 字。
- **仓库实际**：
  - “全量可读”不成立：`sorting_result` / `sorting_pick` / `brew_*` / `house_first_*` / `task2_*` 等节点既不在 main 数据里，也没有读取代码。
  - “49 + 9×2”只对应 D第二周交付分支。
  - `{top_house}` 0 处成立，但 main 已无 result 节点，属“空成立”。
  - 台词 ≤25 字对 main 剧情 lines 成立（最长 22）。
- **建议**：验收表改成“按提交分组”的实测结果，并列出“被代码实际读取的节点清单”。

### 3.14 合并顺序说明（P2）

- **文档原文**：先合第一期 PR，再合本期，否则冲突（[L159-L161](D第二期交付说明.md#L159-L161)）。
- **仓库实际**：两个分支都已进 main；再按该顺序操作已无意义。
- **建议**：标为历史说明，删除操作步骤。

---

## 4. [D第二期答辩故事亮点清单.md](D第二期答辩故事亮点清单.md)

### 4.1 亮点 1“口令式教学 / 0/1/2/1”（部分成立，P1）

- **文档原文**：原料剂量、搅拌要求全由海格台词念出；“这瓶不用搅，看着它就行”；0/1/2/1 节奏（[L7-L11](D第二期答辩故事亮点清单.md#L7-L11)）。
- **仓库实际**：`stirSteps` 的 0/1/2/1 成立；但 main **没有** `hagrid_teach_stir` 节点，“这瓶不用搅，看着它就行”这句话不在 main 的 story.json 里；教程只有 `hagrid_intro_2` 末尾“萤火虫粉，放三份。”。舒缓配方点搅拌时由代码弹提示（[brewingpage.cpp](src/pages/brewingpage.cpp#L508-L513)），不是海格台词。
- **建议**：答辩讲“配方数值/提示由数据与 UI 共同承担”更稳；若要保留“海格念出不用搅”，需恢复 `hagrid_teach_stir` 并在开始熬制时触发。

### 4.2 亮点 2“失败有温度 / 四类失败台词”（部分成立，P1）

- **文档原文**：失败台词分四类（原料/剂量/顺序/搅拌各一句），状态栏 + 剧情双层（[L13-L17](D第二期答辩故事亮点清单.md#L13-L17)）。
- **仓库实际**：`hagrid_tut_fail` 存在且由失败信号触发（[mainwindow.cpp](src/mainwindow.cpp#L573-L582)），“这瓶算我的”成立；但**没有四类失败文案**，只有通用提示（见 2.11）。
- **建议**：删掉“四类台词”，保留“状态栏通用提示 + 海格剧情兜底”的双层说法。

### 4.3 亮点 3“分院四套结果台词”（不成立，P0）

- **文档原文**：4 句引入；四学院各一段结果台词（勇气/野心/好奇心/忠厚），统一收尾（[L19-L23](D第二期答辩故事亮点清单.md#L19-L23)）。
- **仓库实际**：4 句引入在数据中成立（但同屏显示）；main 没有四套 `sorting_result`，结果页只有一段硬编码文案，包含百分比和“你的心里 X 占了最大一块”，**没有**四学院特质首句。四套台词只存在于 `origin/D第二周交付`，且代码不读。
- **建议**：要么恢复数据并改 SortingPage 读取，要么答辩改成“统一结果文案 + 玩家自选学院”。

### 4.4 亮点 4“三次照面 / 斯莱特林对手”（不成立，P1）

- **文档原文**：开场瞥一眼、失败时远处轻哼、最后从赫敏嘴里听说做坏三瓶扣五分，三次照面零立绘（[L25-L29](D第二期答辩故事亮点清单.md#L25-L29)）。
- **仓库实际**：main 只有 `fail_task2` 的“（远处传来一声轻哼。）”成立；`task2_rival_glance`、`task2_done_3` 均已删除/不存在，没有三次照面。
- **建议**：改成“一次远处轻哼 + 失败提示”的单点设计；或恢复节点并在路由里触发。

### 4.5 亮点 5“伸缩魔药台词”（不成立，P0）

- **文档原文**：“哈！终于不用低头进门了。”用来表现缩身效果（[L31-L35](D第二期答辩故事亮点清单.md#L31-L35)）。
- **仓库实际**：该句在 `task2_done_2`，main 已无此节点（仅 `origin/D第二周交付` 有），代码也从未播放 `task2_done_*`。
- **建议**：从答辩清单删除，或恢复节点与任务二结算剧情。

### 4.6 亮点 6“49 节点全部 JSON 化 / 闲聊 18 句”（P0）

- **文档原文**：分院 5 题 + 49 节点 + 闲聊 18 句都在 `assets/data/*.json`，改一句重启即生效（[L37-L41](D第二期答辩故事亮点清单.md#L37-L41)）。
- **仓库实际**：main 为 23 节点 + 12 句 openers（4 角色 × 3）；quiz 在 JSON；**结果文案、劝说话术硬编码在 sortingpage.cpp**，改 JSON 不会生效；`bg` 字段也不参与背景选择。
- **建议**：把“全部 JSON 化”改成“剧情节点与分院题目 JSON 化，结果/劝说话术仍在代码”；数字按 main 更新。

### 4.7 亮点 7“persona 当 system prompt / 第二周接 chatWithAI”（部分成立，P1）

- **文档原文**：每角色 `persona` + 9 句 openers；第二周接 `chatWithAI()` 时 persona 原样做 system prompt（[L43-L47](D第二期答辩故事亮点清单.md#L43-L47)）。
- **仓库实际**：聊天已接入（火山方舟 OpenAI 兼容接口 + WinHTTP，[mainwindow.cpp](src/mainwindow.cpp#L910-L1180)）；persona 确实作为 system prompt（[L806-L841](src/mainwindow.cpp#L806-L841)）；openers 由 [chatdialog.cpp](src/pages/chatdialog.cpp#L150-L155) 随机取。main 为 4 角色 × 3 句，不是 9 句 × 2；无 `avatar`。
- **建议**：改成“已接入 AI 聊天，persona 直接作为 system prompt”，数字按 main 更新；可补 `config.ini.example` 的演示前提。

### 4.8 亮点 8“第一瓶魔药回到手里”（成立）

- **文档原文**：结局海格塞回第一瓶，“这是你自己做的第一瓶，我一直留着”（[L49-L53](D第二期答辩故事亮点清单.md#L49-L53)）。
- **仓库实际**：main 的 `ending_4` 含该句，结局链 `ending_1→2→3→4→ending_credit` 在 [mainwindow.cpp](src/mainwindow.cpp#L369-L392) 正常路由；`ending_credit` 现有 2 句（`c2b6870`/`dbaf07a` 补的收束台词）。
- **建议**：保留；如引用收束句，补上“这一年的魔药之旅，到这里先告一段落”。

### 4.9 亮点 9“90% 通用 + 10% 差异化”（部分不成立，P1）

- **文档原文**：四学院差异只做在“第一句话 + 分院帽结果/确认台词”（各 4 套 × 2~3 句）（[L55-L59](D第二期答辩故事亮点清单.md#L55-L59)）。
- **仓库实际**：main 只有 `sorting_done_*` 四套 × 2 句；`house_first_*` 和四套结果台词都不存在；结果页只有“最高学院名”一个动态字段。
- **建议**：改成“目前只有确认台词四套 + 结果页最高学院名”，或恢复 `house_first_*`/结果数据后再讲 10%。

### 4.10 演示动线（P1）

- **文档原文**：[L63-L71](D第二期答辩故事亮点清单.md#L63-L71) 建议按亮点 3 → 1 → 2 → 4 → 5 → 7 → 8 → 6/9 演示。
- **仓库实际**：亮点 3、4、5 依赖的节点/文案在 main 不成立；亮点 7 的 AI 聊天已可用但需要 `config.ini` 填 Key；亮点 6 的“现场改 JSON 热更新”只对 story 节点/quiz 有效，改结果/劝说话术无效。
- **建议**：按当前 main 重排动线，删掉 3/4/5 或先恢复内容；演示前明确 API Key 配置。

---

## 5. [README.md](README.md)

### 5.1 “当前进度（第一周）/ P4 操作台熬制逻辑（B 进行中）”（P0）

- **文档原文**：[L18-L24](README.md#L18-L24) 把进度标为“第一周”，并列出“P4 操作台熬制逻辑（B 进行中）”未完成。
- **仓库实际**：[brewingpage.cpp](src/pages/brewingpage.cpp) 已完整实现 4 槽位、7 原料、剂量加减、`stirSteps` 搅拌、倒计时/进度条、成功/失败图、任务进度、存档衔接；另有聊天 AI、菜单/任务/简介/聊天列表等。
- **建议**：改成“当前进度”并全部勾选；补聊天 AI、任务/菜单弹窗、分院 UI、存档校验等已完成项。

### 5.2 项目结构不完整（P1）

- **文档原文**：[L11-L16](README.md#L11-L16) 只写 `src/pages/：各页面 UI (标题/剧情/操作台/弹窗等)`、`assets/data`、`assets/images`。
- **仓库实际**：`src/` 有 `arkclient`、`gamedata`、`mainwindow`；`src/pages/` 有 11 个页面/对话框类（6 个全屏页面 + `ChatListPage`/`ChatDialog`/`MenuDialog`/`TaskDialog`/`IntroDialog`）；`DialogPage` 是空壳（只 `qDebug`，`showDialog()` 从未被调用）；`assets/images` 分 backgrounds/chat/controls/dialogs/effects/ingredients/potions/reference；根目录有 `config.ini.example`。
- **建议**：补全目录树与类职责；标注 `DialogPage` 为未使用/待删除；补 `config.ini.example`。

### 5.3 “1280x720 固定尺寸”（P2）

- **文档原文**：[L19](README.md#L19) “主窗口框架（1280x720 固定尺寸）”。
- **仓库实际**：6 个全屏页面固定 1280×720（[mainwindow.cpp](src/mainwindow.cpp#L148-L164)）；但聊天列表/聊天详情 480×800、菜单 450×597、任务 500×786、简介 1280×720 全屏遮罩（[chatlistpage.cpp](src/pages/chatlistpage.cpp#L12)、[chatdialog.cpp](src/pages/chatdialog.cpp#L27)、[menudialog.cpp](src/pages/menudialog.cpp#L37)、[taskdialog.cpp](src/pages/taskdialog.cpp#L45)）。
- **建议**：改成“全屏页面 1280×720，弹窗为竖版固定尺寸”。

### 5.4 缺少 API 配置说明（P1）

- **文档原文**：运行说明只有 Qt 安装和运行三步（[L5-L9](README.md#L5-L9)）。
- **仓库实际**：聊天功能依赖 `config.ini`（`[api] url/key/model`、`[chat] historyLimit/fallbackOnError/restoreHistory`），模板为 [config.ini.example](config.ini.example)；`config.ini` 被 [.gitignore](.gitignore#L12-L14) 忽略。
- **建议**：加一步“复制 `config.ini.example` 为 `config.ini` 并填 API Key；不填则聊天走本地兜底/失败提示”。

### 5.5 路由实现与控件现状（P2）

- **文档原文**：[L20](README.md#L20) “页面路由跳转框架”。
- **仓库实际**：MainWindow 隐藏自身，创建 6 个独立顶层窗口 + 5 个 QDialog，用 `hideAllPages()/show()` 切换（[mainwindow.cpp](src/mainwindow.cpp#L121-L176)），不是 `QStackedWidget`；`MenuDialog` 只有继续/保存/返回首页/退出 4 个透明按钮（[menudialog.cpp](src/pages/menudialog.cpp#L57-L87)），`newGameClicked` 信号从未发出，MainWindow 对它的连接是死代码（[mainwindow.cpp](src/mainwindow.cpp#L517-L531)）。
- **建议**：README 不必写这么细，但若写“路由框架”，建议注明“独立窗口 hide/show”；文档/答辩若提“菜单新游戏”，当前菜单里没有该按钮。

---

## 6. assets / data / qrc / pro 专项核对

### 6.1 data 现状

| 文件 | main 实际 | 说明 |
|---|---|---|
| [story.json](assets/data/story.json) | 5 题 × 4 选项；23 节点；无重复 id；最长台词 22 字 | 无 `sorting_result`/`sorting_pick`/`brew_*`/`task2_*`/`house_first_*` 等；仅 `sorting_start` 有 `bg: "hall"` |
| [recipes.json](assets/data/recipes.json) | 4 配方 + 3 任务；v2 字段 | `stirSteps` 0/1/2/1；无 `dose`/顶层 `minDose`/`maxDose`/`orderRequired` |
| [characters.json](assets/data/characters.json) | 4 角色 × 3 openers；有 `persona`/`intro`；无 `avatar` | 无 `house_friend` |

### 6.2 assets.qrc（P1）

- **实际**：[assets.qrc](assets.qrc) 共 54 条 `<file>`，逐条对应的磁盘文件都存在，无失效条目。
- **未登记但存在的素材**（10 个）：
  - `assets/images/controls/button_quantity.png`（代码也未使用）
  - `assets/images/dialogs/dialog_sorting_hat_consideration_bg_v2.png`（代码用的是 v1，见 [sortingpage.cpp](src/pages/sortingpage.cpp#L336)）
  - `assets/images/effects/effect_failure_smoke_source.png`、`effect_magic_sparkle_source.png`、`effect_success_sparkle_source.png`（代码未使用）
  - `bg_home_title_original.png`、`bg_sorting_result_original.png`、`ref_menu_with_buttons_original.png`（原图备份）
  - `ASSET_MANIFEST.md`、`ASSET_MANIFEST_DETAILED.md`
- **建议**：在素材清单中区分“已注册/未注册/未使用”；若文档提“分院确认框专用背景”，实际是 v1，v2 未登记也未使用；不要按 v2 描述。

### 6.3 素材文件名与文档 id 的映射（P1）

- **实际**：
  - `forgetfulness_potion` → `potion_forgetfulness.png`（代码先试 `potion_forgetfulness_potion.png`，不存在时截掉 `_potion` 兜底，[brewingpage.cpp](src/pages/brewingpage.cpp#L667-L681)）
  - `shrinking_solution` → `potion_shrinking_solution.png`
  - `daffodil_root` → `ingredient_daffodil_root_powder.png`
  - `wormwood`（艾草）→ `ingredient_mugwort.png`
  - `porcupine_quill` → `ingredient_porcupine_quills.png`
- **建议**：文档里的素材对照表直接写“配方 id → 实际文件名 → 代码映射”，避免 C/文档再次按 id 猜文件名。

### 6.4 头像/立绘缺失（P1）

- **实际**：`assets/images` 下没有 `hermione.png`、`house_friend.png` 或任何 `avatar` 素材；聊天列表/聊天详情靠整张 `bg_chat_*.png` 背景图，列表项是透明点击热区（[chatlistpage.cpp](src/pages/chatlistpage.cpp#L54-L75)），不显示 `characters.json` 的 `intro`/`avatar`。
- **建议**：文档删除 `avatar` 字段说明，或明确“头像为背景图内绘制，不单独加载”；若要恢复 `house_friend`，必须先补 `bg_chat_house_friend.png` 和列表项。

### 6.5 story.json 的 `bg` 字段未使用（P1）

- **实际**：只有 `sorting_start` 写了 `"bg": "hall"`；[storypage.cpp](src/pages/storypage.cpp#L104-L179) 完全按 `nodeId` 前缀硬编码背景（学期末羊皮纸 / 赫敏场景 / 海格场景 / 默认卷轴），**不读 `bg` 字段**。
- **建议**：文档若写“bg 待 D 补/按素材清单配背景”，改为“bg 字段当前未被读取，背景由 StoryPage 按节点 id 决定”；否则会误导 A/C。

### 6.6 hogwarts.pro（基本正常，P2）

- **实际**：[hogwarts.pro](hogwarts.pro) 的 14 个 `SOURCES` / 14 个 `HEADERS` 均存在；`QT += core gui widgets network`；`CONFIG += c++17`；`win32: LIBS += -lwinhttp`；`RESOURCES += assets.qrc`；`INCLUDEPATH += $$PWD/src`。与 `arkclient` 的 WinHTTP 实现匹配。
- **注意**：README 让用 MinGW 6.5.3，但 `.pro` 里同时保留了 `msvc:QMAKE_CXXFLAGS += -utf-8` 和 WinHTTP 链接——不是问题，但若写“仅支持某编译器”需核实；当前未编译验证。
- **建议**：文档不必改；README 可补“Windows + Qt 6.5.3（MinGW 或 MSVC）”。

### 6.7 页面/控件现状（供文档引用，P2）

| 类 | 实际控件 |
|---|---|
| `TitlePage` | 背景图 4 个透明按钮（新游戏/继续/简介/退出）+ 版本号 `v2.8.0` |
| `SortingHatPage` | 背景 + 一个文本 QLabel（4 句同屏）+ “戴上分院帽”按钮 |
| `SortingPage` | 题目 QLabel + 动态生成的 4 个选项按钮；结果 QLabel；4 个盖在院徽上的透明按钮；确认 QDialog（“就选这个/我再想想”） |
| `StoryPage` | 背景 + 说话人 QLabel（透明）+ 台词 QLabel + “继续”按钮；逐句推进 |
| `BrewingPage` | 7 原料按钮、4 槽位、每槽 +/- 与剂量数字、搅拌、开始熬制、重置、进度条、结果图、右上菜单/任务/对话 3 个透明导航 |
| `ChatListPage` | 480×800，背景图上 4 个透明热区（写死 4 角色），无文字/头像控件 |
| `ChatDialog` | 480×800，返回热区 + 滚动聊天区 + 输入框 + 发送热区 + “正在输入”提示；按 4 个角色换背景/坐标 |
| `MenuDialog` | 450×597，继续/保存/返回首页/退出 4 个透明按钮 |
| `TaskDialog` | 500×786，滚动任务文本 + 返回按钮 |
| `IntroDialog` | 1280×720，遮罩 + 920×580 面板 + 只读 QTextEdit + 关闭按钮 |
| `DialogPage` | 空壳，仅 `qDebug`；`MainWindow::showDialog()` 无调用方 |

---

## 7. 根目录 `how --stat 25a7a7f` 的来源判断与处理

### 7.1 这不是一条正常命名的文件

- **文件事实**：20,944 字节，465 行；内容是带 ANSI 颜色转义的 `diff --git a/src/mainwindow.cpp b/src/mainwindow.cpp`，只有一个文件、2 个 hunk；`index bde2c4d..df6ac74`。
- **入库记录**：该文件在提交 `b98dbbc 修复` 中与 `src/mainwindow.cpp`、`sortingpage.cpp/h`、`storypage.cpp/h` 一起被加入（`git show --numstat b98dbbc` 显示 `465 0 how --stat 25a7a7f`）。

### 7.2 内容对应的版本

- `bde2c4d` 是 `b98dbbc^` 的 `src/mainwindow.cpp` blob；
- `df6ac74` 是提交 `25a7a7f`（“恢复A自己修改的brewingpage/sortingpage/titlepage版本”）里的 `src/mainwindow.cpp` blob（`git rev-parse 25a7a7f:src/mainwindow.cpp` = `df6ac7467…`）；
- 因此文件内容是一次 **“把 25a7a7f 的 mainwindow.cpp 放回工作区后，对 mainwindow.cpp 做的彩色 diff”** 的输出快照，而不是 `git show --stat` 的统计结果。

### 7.3 为什么说文件名来自命令误写

- 真正的 `git show --stat 25a7a7f` 输出应包含 `brewingpage.cpp/h`、`sortingpage.cpp/h`、`titlepage.cpp/h` 的统计，且不包含 `mainwindow.cpp`；实际 `git show 25a7a7f` 的完整输出约 84,627 字符，与 20,944 字节的文件不符。
- 文件名 `how --stat 25a7a7f` 正好是 `git show --stat 25a7a7f` 去掉开头 `git s` 后的残余，符合“重定向目标把命令尾巴当成文件名”的误操作特征。
- **但**：在 PowerShell 5 中实测 `echo hello > how --stat xxx` 只会生成名为 `how` 的文件（其余作为参数），不会生成带空格的全名；因此具体是哪种 shell/引号/工具捕获造成的，**待确认**。可确认的是“误存 + 误提交”，不是正常交付物。

### 7.4 处理建议（不需要现在删除）

1. 在单独的清理提交中执行 `git rm "how --stat 25a7a7f"`；该文件只是文本残留，删除不影响代码。
2. 同时清理 `git`、`FETCH_HEAD` 两个 0 字节 tracked 文件（`git rm git FETCH_HEAD`）；它们同样像是重定向目标误建的文件（`FETCH_HEAD` 与 `.git/FETCH_HEAD` 同名，容易混淆）。
3. 不建议为这类一次性文件名加 `.gitignore` 规则；建议以后保存命令输出时使用明确的 `out.txt` 之类文件名，并在提交前看 `git status`。
4. 若只是想让仓库干净、不想改写历史，普通 `git rm` + 新提交即可；无需 `filter-branch`/`filter-repo`。

---

## 8. 待确认项（不猜测，需 D/组内拍板）

1. **权威数据以哪个为准**：`main`（23 节点 / 4 角色）、“D第二周交付”（49 节点 / 2 角色）还是“D第二周-角色补充”（4 角色、5/8/5/5 句）？这决定文档是“改成当前 main”还是“恢复旧分支内容”。
2. **是否恢复被删的 26 个节点**：`sorting_result_*`、`sorting_pick_*`、`brew_*`、`task2_*`、`house_first_*`、`task1_done`、`hagrid_teach_stir`、`hagrid_stir_stop`。恢复需同时补 MainWindow/SortingPage 路由，属功能变更。
3. **是否保留 `house_friend` / 学院同学**：当前 main 无该角色、无头像/背景/列表项；若保留需补素材和代码。
4. ~~**熬制秒数减半是否有意**~~ **已确认（2026-12-07）**：3/5/8/10 秒即正式数值，非调试遗留；三份文档已按此口径修订。
5. **`avatar` 字段是否要恢复**：目前无任何头像素材，`intro` 也未被 UI 使用。
6. **`how --stat 25a7a7f` 的具体生成命令**：只能确认内容与误提交，无法从仓库还原当时使用的 shell/引号；如需追责/复盘，需问提交者。
7. **结果文案与劝说话术是否迁回 JSON**：这决定“数据驱动 49 节点”的答辩说法能否成立。
8. **第一期文档是否作为历史归档**：若不归档，需按当前 main 全面重写；建议保留但顶部加“已过时”与对应提交。

---

## 附：本次核查的关键命令（可复现）

```powershell
git status
git branch -a
git log --oneline -20 --decorate
git rev-list --left-right --count main...origin/D第一周交付
git rev-list --left-right --count main...origin/D第二周交付
git show origin/D第二周交付:assets/data/story.json
git show origin/D第二周交付:assets/data/characters.json
git show origin/D第一周交付:assets/data/recipes.json
git log --oneline main -- assets/data/story.json
git log --oneline main -- assets/data/characters.json
git rev-parse 25a7a7f:src/mainwindow.cpp
git show --numstat --format= b98dbbc
```

> 说明：未编译运行，因此“界面实际显示效果”只按代码与素材核对；“编译是否通过/运行时是否报错”不在本次结论内，标注为待确认。
