# 审计材料：可变行数 + 按地图几何 + 泳池推车类型

> **归档文档（按日期/主题冻结，不代表现状）**：现行状态看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0「现行快照」、
> [功能实现状态矩阵.md](功能实现状态矩阵.md)（逐功能）与 [现状数据-自动采集.md](现状数据-自动采集.md)（自动采集的数值）。
> 本文保留当时的判断与验收数字，仅用于追溯，不要据此判断当前完成度。

> 目标读者：另一名 AI 审计者。本文档汇总了 `pvzHE_psv`（PSVita 版植物大战僵尸杂交版移植）在
> `192.168.3.10:/mnt/misc/pvzHE_psv` 工程里，**本次会话**对战斗/渲染层做的源码改动，
> 并明确标注了不属于本次改动、但已存在于远程工作树的预先未提交变更。
>
> 变更基线：相对 git HEAD（未提交），仅本地工作树改动，未推送。
> 构建：远程 `native/build.sh`（bash 调用），`-Werror` 下零 error / 零 warning，产出 `vpk/pvzhyb.vpk`（22.98MB，2026-11-04 16:18）。

---

## 1. 改动目的（用户指令）

1. **草地格式随关卡变化 / 泳池关是原作 6 行不是 5 行**。原作 `.tres` 里 `gridNum / gridBeginPos / gridSize`
   按地图不同：后院家族 6 行 `78x85@(260,60)`、前院/宝藏岛/亡灵村 5 行 `80x98@(260,75)`、屋顶 5 行 `80x82@(260,70)`。
   移植版原本把行数和格几何写死成常量（5 行 / `80x98@75`），需要改成运行时按地图查表。
2. **泳池推车功能优先**：原作泳池推车是独立模块（`TowerDefenseMowerPoolCleaner`），和陆地推车
   分模块生成/渲染；玩法上两者都是「左边缘触发 → 右扫清行 → 出屏消失」。用户要求按行区分推车类型
   （之前口述：后院 1/2/5/6 行陆地推车、3/4 行泳池推车，即 0-indexed 第 2、3 行 = 泳池）。
3. **贴图可暂不烘焙**：泳池推车贴图在 pck 里不存在（Adobe Animate 资源未打包），先复用 `mower.png`，功能优先。

---

## 2. 改动文件清单（本次 8 个文件）

| 文件 | 改动性质 |
|------|----------|
| `native/src/battle/battle_internal.h` | 宏 → 运行时全局；数组定长改 `MAX_ROWS`；`Game` 加 `rows` 字段；加 `mower_type[]` |
| `native/src/battle/battle.c` | 定义几何全局变量；`battle_start` 内 `memset` 之后注入按地图几何；推车生成按类型 |
| `native/src/battle/battle_common.c` | `line_ok` 改用 `battle_map_row_count` + 6 行高位行默认可用；加 `battle_map.h` include |
| `native/src/battle/battle_map.h` | 新增 `MowerType` 枚举、`MapGeom` 结构、4 个几何访问函数 + `battle_map_mower_type` 声明 |
| `native/src/battle/battle_map.c` | 新增 `MAP_GEOM[17]` 查表 + 5 个访问函数实现 + `battle_map_mower_type`；`battle_map_row_is_water` 改用行数查表 |
| `native/src/battle/battle_render.c` | `draw_mowers` 按 `mower_type` 选 `S_POOL_CLEANER / S_MOWER` **（仅此一处是我的改动，见 §5）** |
| `native/src/rendering/render.h` | `Sprite` 枚举插入 `S_POOL_CLEANER` |
| `native/src/rendering/render.c` | `S_POOL_CLEANER` 暂指向 `mower.png` |

总计：+114 / -17 行。

---

## 3. 逐文件 diff 与设计说明

### 3.1 `battle_internal.h`

```diff
-#define ROWS 5
+#define MAX_ROWS 8
+#define ROWS g.rows   /* 运行时行数（按关卡地图），数组定长用 MAX_ROWS */
 #define COLS 9

-#define GRID_Y 75.0f
-#define CELL_W 80.0f
-#define CELL_H 98.0f
+extern float GRID_Y;          /* 网格起点 Y：运行时按地图设定（后院 60 / 其余 75 / 屋顶 70） */
+extern float CELL_W;          /* 单格宽：运行时按地图设定（后院 78 / 其余 80） */
+extern float CELL_H;          /* 单格高：运行时按地图设定（后院 85 / 其余 98 / 屋顶 82） */
 #define PLANT_OFFSET 50.0f
-#define MOWER_WORLD_X 230.0f
+extern float MOWER_WORLD_X;   /* 推车世界 x：运行时按 cell_w 计算（见 battle_start） */

-#define LAWN_CENTER_X (GRID_X + COLS * CELL_W * 0.5f)
-#define CAM_X (LAWN_CENTER_X - (SCREEN_W * 0.5f) / WORLD_SCALE)
+extern float CAM_X;            /* 摄像机 x：运行时按 cell_w 计算（见 battle_start） */
```

```diff
-	Plant plants[ROWS][COLS][TD_SLOT_COUNT];
+	Plant plants[MAX_ROWS][COLS][TD_SLOT_COUNT];
 	...
 	int  selected;
+	int rows;                 /* 本关实际行数（5=前院/屋顶，6=后院），由 battle_start 按地图设定 */
 	int cursor_row, cursor_col;
 	int shovel;
-	int mower_alive[ROWS];
-	float mower_x[ROWS];
-	int mower_running[ROWS];
+	int mower_alive[MAX_ROWS];
+	float mower_x[MAX_ROWS];
+	int mower_running[MAX_ROWS];
+	int mower_type[MAX_ROWS];   /* 每行推车类型：MOWER_LAND / MOWER_POOL / MOWER_NONE */
```

**设计理由**：保留 `ROWS` 宏名（重定义为 `g.rows`），使约 30 处循环 `for r < ROWS` 无需改动；
只有**定长数组声明**改用 `MAX_ROWS`，避免 VLA。几何宏改为 `extern float`，由 `battle.c` 定义并在
`battle_start` 里按地图赋值。`Game` 新增 `rows` 字段承载本关实际行数。

### 3.2 `battle.c`

```diff
 Game g;
+/* 几何参数：运行时按地图设定（见 battle_start 中 battle_map_* 查询）。
+ * 默认值为前院，供 early 访问与 memset 之前的安全回退。 */
+float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;
```

```diff
 	if (lv) g_level = lv;
 	if (!g_level) return;
 	memset(&g, 0, sizeof(g));
+
+	/* 按地图设定本关几何：行数 / 每格尺寸 / 起点。必须放在 memset 之后——否则 g.rows 会被清零。 */
+	{
+		g.rows        = battle_map_row_count(g_level);
+		CELL_W        = battle_map_cell_w(g_level);
+		CELL_H        = battle_map_cell_h(g_level);
+		GRID_Y        = battle_map_grid_y(g_level);
+		MOWER_WORLD_X = GRID_X - CELL_W * 0.5f + 10.0f;
+		CAM_X         = GRID_X + (float)COLS * CELL_W * 0.5f
+		               - (SCREEN_W * 0.5f) / WORLD_SCALE;
+	}
```

```diff
 	for (int r = 0; r < ROWS; r++) {
-		g.mower_alive[r] = line_ok(g_level, r) ? 1 : 0;
-		
+		int mt = battle_map_mower_type(g_level, r);
+		g.mower_type[r] = mt;
+		g.mower_alive[r] = (mt != MOWER_NONE && line_ok(g_level, r)) ? 1 : 0;
 		g.mower_x[r] = W2SX(MOWER_WORLD_X);
 	}
```

**设计理由**：几何赋值必须在 `memset(&g,0,...)` **之后**（这是初版踩的坑，否则 `g.rows` 被清零）。
`CAM_X` 公式默认值代入前院数值得 90.6，与旧宏值一致；后院 `CELL_W=78` → `MOWER_WORLD_X=231`，微调可接受。
推车生成：`MOWER_NONE`（屋顶/越界）直接不生成推车；否则按 `line_ok` 判定该行是否启用。

### 3.3 `battle_common.c`

```diff
 #include "battle_common.h"
+#include "battle_map.h"   /* battle_map_row_count */

 int line_ok(const TowerDefenseLevelConfig *level, int row) {
-	if (row < 0 || row >= ROWS) return 0;
+	/* 行数由地图决定（前院 5 行 / 后院 6 行…），不再写死常量。 */
+	int rc = battle_map_row_count(level);
+	if (row < 0 || row >= rc) return 0;
 	if (!level) return 1;
-	return (level->lineMask >> row) & 1;
+	unsigned m = level->lineMask;
+	if (m == 0) return 1;
+	/* 关卡 lineMask 按 5 行烘焙；6 行地图多出来的高位行默认可用，避免第 6 行被锁死。 */
+	int bits = 0; unsigned mm = m; while (mm) { bits++; mm >>= 1; }
+	if (rc > 5 && row >= bits) return 1;
+	if (row >= 31) return 1;
+	return (m >> row) & 1;
 }
```

**设计理由**：`lineMask` 是关卡数据里按 5 行烘焙的位掩码（`gen_levels.py` 生成）。6 行地图多出的第 6 行
（0-indexed 5）在原 mask 里没有对应位，直接 `(mask>>5)&1` 会得到 0 → 第 6 行被锁死。
启发式：当 `rc>5` 且 `row >= 已用位数` 时默认启用（假设多出的行都是可用草地）。`row>=31` 兜底防 UB。

### 3.4 `battle_map.h` / `battle_map.c`

`battle_map.h` 新增：

```c
typedef enum { MOWER_NONE = 0, MOWER_LAND, MOWER_POOL } MowerType;
typedef struct { int rows; float grid_y; float cell_w; float cell_h; } MapGeom;

int  battle_map_row_count(const TowerDefenseLevelConfig *lv);
float battle_map_grid_y(const TowerDefenseLevelConfig *lv);
float battle_map_cell_w(const TowerDefenseLevelConfig *lv);
float battle_map_cell_h(const TowerDefenseLevelConfig *lv);
MowerType battle_map_mower_type(const TowerDefenseLevelConfig *lv, int row);
```

`battle_map.c` 新增 `MAP_GEOM[17]`（按 `MapKind` 指定初始化，覆盖全部 17 种地图）及访问函数：

```c
static const MapGeom MAP_GEOM[MAP_COUNT] = {
    [MAP_FRONTLAWN]           = { 5, 75, 80, 98 },
    [MAP_FRONTLAWN_EMPTY]     = { 5, 75, 80, 98 },
    [MAP_FRONTLAWN_NIGHT]     = { 5, 75, 80, 98 },
    [MAP_BACKYARD]            = { 6, 60, 78, 85 },
    [MAP_BACKYARD_NIGHT]      = { 6, 60, 78, 85 },
    [MAP_BACKYARD_FULL]       = { 6, 60, 78, 85 },
    [MAP_BACKYARD_NIGHT_FULL] = { 6, 60, 78, 85 },
    [MAP_ROOF]                = { 5, 70, 80, 82 },
    [MAP_ROOF_NIGHT]          = { 5, 70, 80, 82 },
    [MAP_TREASURE_FRONTLAWN]        = { 5, 75, 80, 98 },
    [MAP_TREASURE_FRONTLAWN_NIGHT]  = { 5, 75, 80, 98 },
    [MAP_TREASURE_BACKYARD]         = { 5, 75, 80, 98 },
    [MAP_TREASURE_BACKYARD_NIGHT]   = { 5, 75, 80, 98 },
    [MAP_UNDEAD_LAWN]          = { 5, 75, 80, 98 },
    [MAP_UNDEAD_HALFLAWN]      = { 5, 75, 80, 98 },
    [MAP_UNDEAD_EMPTY]         = { 5, 75, 80, 98 },
    [MAP_UNDEAD_BROKEN]        = { 5, 75, 80, 98 },
};

MowerType battle_map_mower_type(const TowerDefenseLevelConfig *lv, int row) {
    const MapDef *d = battle_map_def_for(lv);
    if (row < 0 || row >= battle_map_row_count(lv)) return MOWER_NONE; /* 越界：无推车 */
    if (d->is_roof) return MOWER_NONE;                      /* 屋顶无小推车 */
    if ((d->pool_rows >> row) & 1) return MOWER_POOL;        /* 水池行=泳池推车 */
    return MOWER_LAND;                                      /* 陆地行=前院小推车 */
}
```

**设计理由**：`MapDef` 结构体（8 字段 + 位置初始化器 `MAP_DEFS`）**完全未改**，避免改字段顺序连累整表错位。
几何独立成 `MAP_GEOM` 查表。数值全部来自远程 `work/pck_extract/Asset/Config/Map/*.tres` 真实配置核验
（Backyard `gridNum(9,6)` `pos(260,60)` `size(78,85)`；Frontlawn/Treasure/Undead `pos(260,75)` `size(80,98)`；
Roof `pos(260,70)` `size(80,82)`）。

**推车类型判定**：水池行用既有 `MapDef.pool_rows` 掩码（后院 `0x0C` = 0-indexed 2,3 行 = 泳池；其余陆地）。
屋顶 `is_roof` → `MOWER_NONE`（原作屋顶无小推车）。越界 → `MOWER_NONE`。

### 3.5 `battle_render.c`（仅 `draw_mowers` 是我的改动，见 §5 警示）

```diff
     for (int r = 0; r < ROWS; r++) {
         if (!world->mower_alive[r] && !world->mower_running[r]) continue;
-        draw_sprite_center(spr(S_MOWER), world->mower_x[r], cell_bottom(r) - S(58.0f), S(58.0f), 0);
+        /* 泳池推车与陆地推车是不同模块：水池行用 S_POOL_CLEANER，陆地行用 S_MOWER */
+        int spr_id = (world->mower_type[r] == MOWER_POOL) ? S_POOL_CLEANER : S_MOWER;
+        draw_sprite_center(spr(spr_id), world->mower_x[r], cell_bottom(r) - S(58.0f), S(58.0f), 0);
     }
```

### 3.6 `render.h` / `render.c`

```diff
 enum {
-	S_BG = 0, S_ZOMBIE, S_MOWER, S_PEA, S_SNOWPEA, S_SUN,
+	S_BG = 0, S_ZOMBIE, S_MOWER, S_POOL_CLEANER, S_PEA, S_SNOWPEA, S_SUN,
```

```diff
 	[S_MOWER]              = { "app0:assets/game/mower.png", 1 },
+	[S_POOL_CLEANER]       = { "app0:assets/game/mower.png", 1 },  /* 暂复用 mower.png，泳池推车贴图烘焙后替换 */
```

---

## 4. 审计要点 / 潜在风险（请重点核对）

1. **`MAP_GEOM` 覆盖完整性**：枚举 `MAP_COUNT=17`，`MAP_GEOM` 用指定初始化器**显式覆盖全部 17 种**，
   无零初始化缺口（已逐条核对）。**潜在脆弱性**（非当前 bug）：若将来新增 `MapKind` 而未补 `MAP_GEOM` 条目，
   该种类会静默得到 `rows=0`（无可用行 → 关卡渲染全空）。建议加 `default` 兜底或在 `battle_map_row_count`
   里对越界 kind 返回前院默认值。

2. **`line_ok` 的 6 行高位默认可用启发式**：`rc>5 && row>=bits ⇒ return 1` 假设任何 6 行地图多出的行都是
   可用草地。已确认后院家族 6 行全可用、与用户「6 行」一致。**但**该启发式是「宁可启用」——若将来出现某 6 行
   地图原本想禁用某一高位行（lineMask 只置了低位），会被错误启用。请核对每个 6 行关卡的 `lineMask` 语义是否
   真的是「全 6 行可用」。

3. **`ROWS` 宏现在是 `g.rows`（运行时）**：已 `grep` 全 `src/` 确认无编译期常量上下文残留
   （无 `[ROWS]` 静态数组声明、`_Static_assert(ROWS...)` 等）。所有用法均为循环边界 / 运行时下标。
   数组声明均用 `MAX_ROWS`。**请复核**：是否有任何代码在 `battle_start` 之前、或 `g.rows` 未初始化时
   读取 `ROWS`（此时 `g.rows=0`）。`extern float` 几何默认值为前院，但 `g.rows` 默认 0 —— 若存在早于
   `battle_start` 的渲染/输入路径，行循环会跑 0 次。单局生命周期内 `battle_start` 必先于渲染，应安全。

4. **`MOWER_WORLD_X` / `CAM_X` 在 `memset` 之后赋值**：已正确处理（初版曾踩坑：放在 `memset` 前被清零）。
   这两个全局还被 `battle_geometry.h`(`W2SX`)、`battle_input.c` 使用，它们经 include 链拿到 `extern` 声明，
   编译通过。请确认没有其他编译单元在 `battle_start` 之前读取这两个值并依赖其正确几何。

5. **泳池推车贴图暂复用 `mower.png`**：`S_POOL_CLEANER` 当前指向 `mower.png`，即泳池推车与陆地推车
   **视觉无区分**，仅类型标记不同（影响后续若有不同清行表现/音效）。功能逻辑一致。待 pck 烘焙真实泳池推车图后替换。

6. **屋顶 `is_roof` 仍占位未接线**：`battle_map_mower_type` 对屋顶返回 `MOWER_NONE`（无推车），符合原作；
   但屋顶斜坡机制本身尚未实现（独立于本次改动），审计时注意别把「屋顶无推车」误判为遗漏。

7. **`battle_map_row_is_water` 改用 `battle_map_row_count`**：原 `ROWS` → 现 `battle_map_row_count(lv)`，
   行为等价（仅行数来源变化），水池掩码仍用 `battle_map_pool_rows`（既有逻辑）。

---

## 5. ⚠️ 重要：本次改动之外的预先未提交变更（请勿误判为本次引入）

`battle_render.c` 的 `git diff` 里**除了**上面的 `draw_mowers` 改动，还包含以下内容 —— **它们不是本次会话改的**，
是远程工作树上更早会话遗留、尚未提交到 git 的改动：

```diff
+#include "battle_render_order.h"
 ...
 static void draw_zombies(const Game *world) {
-    for (int row = 0; row < ROWS; row++) {
-        for (int i = 0; i < ZOMBIE_COUNT; i++) {
-            const Zombie *z = &world->zombies[i];
-            if (z->used && z->row == row) draw_one_zombie(z, row);
-        }
-    }
+    /* CPU-only ordering preserves row-major and pool-index draw order. */
+    int order[ZOMBIE_COUNT];
+    int count=battle_zombie_draw_order(world->zombies,ROWS,order);
+    for (int i=0;i<count;++i) {
+        const Zombie *z=&world->zombies[order[i]];
+        draw_one_zombie(z,z->row);
+    }
 }
```

审计者请将其与本次「可变行数 + 泳池推车」改动**分开评估**。本次会话只在 `battle_render.c` 动了 `draw_mowers`
一处（`+battle_render_order.h` 和 `draw_zombies` 重排属历史遗留）。

---

## 6. 构建与验证状态

- 远程 `native/build.sh`（`bash` 调用，因 `build.sh` 无执行位）编译通过：`-Werror` 下 **0 error / 0 warning**。
- 产物 `vpk/pvzhyb.vpk` 22.98MB，时间戳 2026-11-04 16:18。
- **未自动推送**：用户装包需自行把 `vpk/PVZH` 整目录覆盖到 PSV `ux0:data/`。
- 改动落盘走 SSH（`192.168.3.10`），未通过 `Q:` 挂载覆盖（工程约定）。
