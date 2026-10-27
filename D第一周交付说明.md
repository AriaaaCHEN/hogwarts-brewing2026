# D 第一周交付说明

> **这份文档是什么**：D 第一周全部产出的交付说明 + 联调对照表。A、B、C 各取所需：A 看格式确认和结构体升级点，B 看节点触发时机，C 看素材对照。
> **本次交付内容**：`assets/data/` 下的 `story.json`（分院 5 题 + 43 个剧情节点）、`recipes.json`（四款魔药完整配方 + 搅拌参数）、`characters.json`（闲聊开场白 + 人设提示词）。
> **文本口径**：全文统一"魔药"；四款魔药严格按第一周分工文档的定案配方表（舒缓宁神 / 治疗疖子 / 遗忘 / 伸缩魔药）。

---

## 一、与 A 已有代码的对齐说明（重要，A 先看这里）

本分支的三个 JSON 已经**对齐 main 分支 `gamedata.cpp` 的现有读取逻辑**，`loadAll()` 现在就能读，不报错。具体对齐点：

1. **配方 id 沿用你（A）在 main 里写的前两个**：`calming_draught`、`cure_for_boils`；新增的两款按同样风格命名：`forgetting_potion`（遗忘魔药）、`shrinking_solution`（伸缩魔药）。B 的 `setupTask` 引用配方时请用这四个 id。
2. **ingredients 保留 `dose` 字段**（你的 `QPair<QString,int>` 现在就能读），同时**新增 `min` / `max` 两个可选字段**：定案里荨麻是"2~4 份"的浮动剂量、艾草是"1~2 份"，单一 int 存不下。当前 `dose` 写的是浮动范围的中值（荨麻写 3、艾草写 2），你的代码读它不报错；等你把 `QPair<QString,int>` 升级成范围结构（如 `QList<DoseRange>`，`DoseRange{QString id; int min; int max;}`）后，判定改读 min/max。
3. **新增 `stir` 字段**（搅拌次数：3 / 4 / 5 / 7）：你现有代码不读它也不会报错（JSON 多余字段会被忽略）。等 B 的搅拌按钮做好后，`Recipe` 加 `int stirCount`、`loadAll()` 加一行 `r.stirCount = obj.value("stir").toInt(3);` 即可。这是全组确认过的搅拌机制（一个按钮，计数显示"搅拌（2/5）"），参数表见第六节。
4. **name 统一改成了"魔药"**：你 main 里占位的"治疗疖子药水"已按全组口径改成"治疗疖子魔药"，其余三个名字沿用定案。
5. `story.json` 和 `characters.json` 原来是空 `{}` 占位，现在已填全。你的 `loadAll()` 还没读这两个文件，等写剧情读取逻辑时按分工文档第八章格式（`sorting_quiz` 数组 + `nodes` 数组，节点 = `id / speaker / bg / lines`）解析即可，qrc 里三个文件都已注册，不用动。

---

## 二、story.json 说明（给 A、B）

### 2.1 格式

严格按分工文档第八章：顶层 `sorting_quiz` 数组 + `nodes` 数组；节点 = `id / speaker / bg / lines`（lines 为字符串数组）。`bg` 只在 `sorting_start` 保留定案的 `"hall"`，其余节点暂未写 bg，需要配背景时 D 再补。占位符只用了定案的 `{top_house}`（分院帽结果页和确认台词两处）。

### 2.2 台词来源

- **定案原文，未改动**：分院帽开场与结果页台词、sorting_pick_g 的"劝一句"（分工文档表 19 范例）、hagrid_intro_1（表 20 范例）、海格"这瓶算我的"、赫敏撞书四句、赫敏"做坏三瓶扣五分"、unlock_hint_hermione（策划案解锁提示原文）、结局"这是你自己做的第一瓶，我一直留着""下学期见""才刚刚开始"。
- **新拟稿，组里可提意见**：sorting_quiz 第 2~5 题（第 1 题是第八章示例原题）、sorting_pick_s/r/h、sorting_done、搅拌教学台词、守锅台词、失败台词、回响台词、伸缩魔药剧情、四学院第一句话、闲聊开场白。

### 2.3 节点触发时机（请 B 按这个接线）

| 节点 | 触发时机（建议） |
|---|---|
| sorting_pick_g / _s / _r / _h | 玩家点对应学院徽章时播放 |
| sorting_done | 学院确认后播放 |
| hagrid_teach_stir | 教程关**第一次**开始熬制后（搅拌教学，把"搅三下"念出来） |
| hagrid_stir_stop | 教程关玩家超过 3 次搅拌时（彩蛋，可不做，判定提示兜底） |
| hagrid_tut_fail | 教程关失败时 |
| brew_calm / brew_boil_cure / brew_forget / brew_shrinking | 对应魔药开始熬制后，底部对话栏播一句守锅台词（教程第二次起也走 brew_calm） |
| fail_task1 / fail_task2 | 任务一 / 任务二失败时（底部对话栏，不切全屏剧情） |
| task2_rival_glance | 任务二遗忘魔药开场后、进 P4 前播（斯莱特林对手第一次照面） |
| house_first_g / _s / _r / _h | 学院角色解锁时按玩家学院播第一句话 |

### 2.4 章节播放顺序建议

1. **分院**：sorting_start →（答题）→ sorting_result → sorting_pick_{按所点学院} → sorting_done
2. **教程**：hagrid_intro_1 → hagrid_intro_2 →（P4 操作；首熬播 hagrid_teach_stir，失败播 hagrid_tut_fail，重熬播 brew_calm）→ 成功播 hagrid_tut_done
3. **任务一**：task1_open →（P4；熬制播 brew_boil_cure，失败播 fail_task1）→ task1_done
4. **解锁赫敏**：hermione_meet_1 → 2 → 3 → 4 → unlock_hint_hermione
5. **任务二·遗忘魔药**：task2_open → task2_rival_glance →（P4；熬制播 brew_forget，失败播 fail_task2）
6. **任务二·伸缩魔药**：task2_shrink_1 → 2 →（P4；熬制播 brew_shrinking，失败播 fail_task2）→ task2_done_1 → 2 → 3 → unlock_hint_house → house_first_{按学院}
7. **结局**：ending_1 → 2 → 3 → 4 → ending_credit

任务二共 5 瓶（3 遗忘 + 2 伸缩），建议做完 3 瓶遗忘再触发伸缩魔药委托（setupTask 顺序已定 3+2）。

---

## 三、原料 id 对照表（给 B 的原料列表、C 的图标命名）

| id | 中文名 | 出现在 |
|---|---|---|
| firefly_powder | 萤火虫粉 | 舒缓宁神 |
| snake_fang | 蛇牙 | 治疗疖子 |
| porcupine_quill | 豪猪刺 | 治疗疖子 |
| nettle | 荨麻 | 遗忘 |
| worm | 蠕虫 | 遗忘 |
| asphodel_root | 水仙根粉 | 伸缩魔药 |
| wormwood | 艾草 | 伸缩魔药 |

**请 C 注意**：配方表实际用到 **7 种**原料，但分工文档第三章写的是"共 6 种"（"水仙根粉+艾草"可能被算成了一组）——图标工作量请按 7 个数，群里对一下口径。伸缩魔药成品是**橙红**瓶（建议素材按颜色命名 `potion_orange.png`，别按魔药名命名）。

---

## 四、characters.json 说明（给 A）

格式没在第八章定案，D 按人物列表需要拟了个最简结构：

```json
{
  "characters": [
    {"id": "...", "name": "...", "avatar": "...", "intro": "...", "openers": ["..."], "persona": "..."}
  ]
}
```

- `id` / `name` / `avatar`（C 的立绘文件名）/ `intro`（人物列表显示的一句话）归 P5.1 人物列表用；
- `openers`（每角色 5 句闲聊开场白）+ `persona`（人设提示词）是第一周分工里周六任务的产出，第二周接 `chatWithAI()` 时把 persona 当 system prompt、opener 随机挑一句当开场白；
- 学院角色用 `house_friend` 一个 id 占位（90% 文案通用，学院差异在 story.json 的 house_first_* 里体现），具体人名策划案说后续再定。

---

## 五、状态栏失败提示四句（给 B 的判定文案，保持定案短句风格）

| 判定项 | 提示文案 |
|---|---|
| 原料不对 | "原料放错了。" |
| 剂量超范围 | "剂量不对。"（定案原文） |
| 顺序不对 | "顺序错了。"（定案原文） |
| 搅拌次数不对 | "搅拌次数不对。" |

判定顺序：**原料 → 剂量 → 顺序 → 搅拌**，报第一个错的。

---

## 六、搅拌参数与配方数据（全组过目）

| 魔药 | 配方 id | 原料与剂量 | 搅拌次数 | 熬制秒数 |
|---|---|---|---|---|
| 舒缓宁神药剂 | calming_draught | 萤火虫粉 ×3 | 3 下 | 5 秒 |
| 治疗疖子魔药 | cure_for_boils | 蛇牙 ×3 + 豪猪刺 ×2 | 4 下 | 10 秒 |
| 遗忘魔药 | forgetting_potion | 荨麻 ×2~4 + 蠕虫 ×1 | 5 下 | 15 秒 |
| 伸缩魔药 | shrinking_solution | 水仙根粉 ×2 + 艾草 ×1~2（先水仙根后艾草） | 7 下 | 20 秒 |

搅拌判定（B）：熬制倒计时期间点"搅拌"按钮累计计数，按钮文字自带进度（"搅拌（2/5）"），倒计时结束时次数 == stir 才算过。加料阶段按钮锁定；超搅不拦截，靠海格彩蛋台词（hagrid_stir_stop，可选）兜底。

---

## 七、群里待确认清单（合并这个 PR 前后都行）

1. **A**：`Recipe` 加 `int stirCount`，`loadAll()` 加一行读 `stir`（第一节第 3 条）
2. **A**：`ingredients` 从 `QPair<QString,int>` 升级成 `DoseRange{min,max}`（荨麻 2~4 存不下单一 int；升级前现有代码读 `dose` 也能跑）
3. **B**：`setupTask` 用四个配方 id（第六节表格）；brew_* / fail_* / hagrid_teach_stir 节点的触发时机（第 2.3 节）
4. **C**：原料图标按 7 个数（第三节），伸缩魔药成品是橙红瓶
5. **口径**：全组统一说"魔药"（recipes.json 的 name 字段已改）

---

## 八、验收对照

- 三个 JSON 均通过 JSON 解析器语法校验；`recipes.json` 的字段与 main 分支 `gamedata.cpp` 的 `loadAll()` 现有逻辑完全兼容，可直接读到 4 个配方、不报错。
- 分院测试 5 题（每题 4 选项、四学院权重齐全）；43 个剧情节点 id 无重复；每句台词 ≤ 25 字。
- 分院帽台词、教程对话、任务一 / 任务二前后剧情、四学院差异化文案、闲聊开场白与人设提示词、结局文本——第一周分工文档里 D 的每日任务全部完成。
