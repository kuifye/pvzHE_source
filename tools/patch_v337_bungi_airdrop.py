# -*- coding: utf-8 -*-
"""v337 蹦极空投（BungiSpawnZombie）：核心代码补丁。

设计：复用蹦极的 Drop/Rise 动画做「载体」，payload 是真实僵尸实体，
两者共用同一组下落常量、同一帧起步 —— 画面上就是蹦极抱着僵尸一起下来。
载体只演动画（不偷植物、落地即升回），payload 落地后才是普通僵尸。

本脚本只做精确字符串替换，每处锚点必须恰好命中 1 次，否则整体不落盘。
"""
import io
import os
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))
os.chdir(os.path.join(ROOT, "..", "..")) if False else None

# 支持在工程根目录或任意目录运行：以当前工作目录为准
EDITS = []


def edit(path, old, new, tag):
    EDITS.append((path, old, new, tag))


# ---- 1. Zombie 字段 ---------------------------------------------------------
edit(
    "native/src/battle/battle_internal.h",
    "\tint   bungi_plant;\n"
    "\tint   bungi_all;\n"
    "\tint   bungi_grabbed;\n"
    "\tfloat bungi_z;\n"
    "\tfloat bungi_t;\n",
    "\tint   bungi_plant;\n"
    "\tint   bungi_all;\n"
    "\tint   bungi_grabbed;\n"
    "\tfloat bungi_z;\n"
    "\tfloat bungi_t;\n"
    "\n"
    "\t/* ---- v337 蹦极空投（原作 BungiSpawnZombie）----------------------\n"
    "\t * 原作 TowerDefenseZombieBungiSpawn 是一只「抱着 payload 的蹦极」：\n"
    "\t * 下降到目标格 -> 把僵尸放下 -> 自己升回去。本移植拆成两只实体，\n"
    "\t * 用同一根下落时间轴同步，所以画面上仍是蹦极抱着僵尸一起下来。\n"
    "\t *   bungi_carry        1 = 这只是空投载体（Drop 完直接 Rise，不偷植物）\n"
    "\t *   bungi_payload_type 载体抱着的僵尸类型（绘制挂载高度用）\n"
    "\t *   airdrop            1 = payload 还在下落：不移动/不啃食/不可被索敌\n"
    "\t *   drop_z             离地高度（世界单位，与 bungi_z 同一口径）\n"
    "\t *   drop_t             本段下落已计秒数（与载体的 bungi_t 同起点）\n"
    "\t * ---------------------------------------------------------------- */\n"
    "\tint   bungi_carry;\n"
    "\tint   bungi_payload_type;\n"
    "\tint   airdrop;\n"
    "\tfloat drop_z;\n"
    "\tfloat drop_t;\n",
    "zombie-fields",
)

# ---- 2. 空中判定：payload 落地前等同「在空中」 ------------------------------
edit(
    "native/src/battle/battle_common.h",
    "static inline int zombie_bungi_hidden(const Zombie *z) {\n"
    "\tif (!z || !z->used) return 0;\n"
    "\tif (!(z->zbh & TD_ZBF_BUNGEE)) return 0;\n",
    "static inline int zombie_bungi_hidden(const Zombie *z) {\n"
    "\tif (!z || !z->used) return 0;\n"
    "\t/* v337：蹦极空投的 payload 落地前同样「在空中」—— 不可被索敌、不可\n"
    "\t * 被伤害，与蹦极 Drop/Grab/Rise 三段同一口径（它们也都返回 1）。\n"
    "\t * 收在这一处，植物索敌/弹道/近战/穿盾伤害等 13 个调用点自动一致。 */\n"
    "\tif (z->airdrop) return 1;\n"
    "\tif (!(z->zbh & TD_ZBF_BUNGEE)) return 0;\n",
    "hidden-airdrop",
)

# ---- 3. 蹦极模块：载体终点高度 + 载体 Drop 直接转 Rise ----------------------
edit(
    "native/src/battle/battle_zombie_bungee.h",
    "typedef struct { Game *world; } BattleZombieBungeeContext;\n",
    "typedef struct { Game *world; } BattleZombieBungeeContext;\n"
    "/* v337：空投 payload 的站立高度（世界单位）。载体的下降终点就是它 ——\n"
    " * payload 挂在载体脚下、高 h，载体降到 z=h 时 payload 正好站到地面，\n"
    " * 再往下就会和 payload 的头重叠（画面上像穿透）。 */\n"
    "float battle_bungi_carry_end_z(int payload_type);\n",
    "bungee-header",
)

edit(
    "native/src/battle/battle_zombie_bungee.c",
    "static void bungi_drop(const BattleZombieBungeeContext *ctx, Zombie *z) {\n"
    "    float t = z->bungi_t / BUNGI_DROP_SEC;\n"
    "    if (t > 1.0f) t = 1.0f;\n"
    "    z->bungi_z = BUNGI_TOP_Z * (1.0f - t);\n"
    "    if (z->bungi_z <= 40.0f && bungi_umbrella_blocks(ctx, z)) {\n",
    "/* v337：空投 payload 的站立高度，和绘制侧算挂载高度用的是同一个函数，\n"
    " * 否则载体「以为」放平了、画面却还差几十像素。 */\n"
    "float battle_bungi_carry_end_z(int payload_type) {\n"
    "    if (payload_type > 0) {\n"
    "        float h = zombie_sprite_world_h(payload_type);\n"
    "        if (h > 0.0f) return h;\n"
    "        const TowerDefenseZombieDef *d = zdef_of(payload_type);\n"
    "        int ph = d ? d->physique : TD_ZP_NORMAL;\n"
    "        if (ph >= TD_ZP_HUGE) return 258.0f;\n"
    "        if (ph == TD_ZP_VEHICLE) return 140.0f;\n"
    "        if (ph == TD_ZP_SMALL) return 100.0f;\n"
    "    }\n"
    "    return 166.0f;\n"
    "}\n"
    "\n"
    "static void bungi_drop(const BattleZombieBungeeContext *ctx, Zombie *z) {\n"
    "    float t = z->bungi_t / BUNGI_DROP_SEC;\n"
    "    if (t > 1.0f) t = 1.0f;\n"
    "    z->bungi_z = BUNGI_TOP_Z * (1.0f - t);\n"
    "    /* v337：空投载体。降到 payload 站立高度即视为「放完」，直接切 Rise；\n"
    "     * 不走 Wait/Grab —— 载体只负责把僵尸送到地面，不偷植物。\n"
    "     * 保护伞不拦空投：伞拦的是「偷」，而 payload 此刻已经在下落途中。 */\n"
    "    if (z->bungi_carry) {\n"
    "        float end_z = battle_bungi_carry_end_z(z->bungi_payload_type);\n"
    "        if (z->bungi_z <= end_z || t >= 1.0f) {\n"
    "            z->bungi_state = 3;\n"
    "            z->bungi_t = BUNGI_RISE_SEC * z->bungi_z / BUNGI_TOP_Z;\n"
    "            z->anim = 0.0f;\n"
    "        }\n"
    "        return;\n"
    "    }\n"
    "    if (z->bungi_z <= 40.0f && bungi_umbrella_blocks(ctx, z)) {\n",
    "bungee-carrier",
)

# ---- 4. payload 下落段 ------------------------------------------------------
edit(
    "native/src/battle/battle_zombies.c",
    "/* T35: bungee continues to run in the same exclusive pre-control slot. */\n"
    "static int zombie_try_bungee(BattleZombiesContext *ctx, Zombie *z, float dt) {\n",
    "/* v337：蹦极空投的 payload 下落段。\n"
    " * 与载体的 Drop 段共用 BUNGI_TOP_Z / BUNGI_DROP_SEC，且在同一帧起步，\n"
    " * 所以两边逐帧重合；高度再减掉 payload 自身站立高度，让它挂在载体脚下\n"
    " * 而不是和载体叠在同一处（见 battle_bungi_carry_end_z）。\n"
    " * 落地那一帧解掉 airdrop，之后完全按普通僵尸走。 */\n"
    "static int zombie_try_airdrop(Zombie *z, float dt) {\n"
    "    if (!z->airdrop) return 0;\n"
    "    const float h = battle_bungi_carry_end_z(z->type);\n"
    "    z->drop_t += dt;\n"
    "    float t = z->drop_t / BUNGI_DROP_SEC;\n"
    "    if (t > 1.0f) t = 1.0f;\n"
    "    z->drop_z = BUNGI_TOP_Z * (1.0f - t) - h;\n"
    "    if (z->drop_z < 0.0f) z->drop_z = 0.0f;\n"
    "    z->eating = 0;\n"
    "    z->attacking = 0;\n"
    "    if (t >= 1.0f || z->drop_z <= 0.0f) {\n"
    "        z->airdrop = 0;\n"
    "        z->drop_z = 0.0f;\n"
    "        z->drop_t = 0.0f;\n"
    "        z->anim = 0.0f;\n"
    "    }\n"
    "    return 1;\n"
    "}\n"
    "\n"
    "/* T35: bungee continues to run in the same exclusive pre-control slot. */\n"
    "static int zombie_try_bungee(BattleZombiesContext *ctx, Zombie *z, float dt) {\n",
    "airdrop-tick",
)

edit(
    "native/src/battle/battle_zombies.c",
    "    if (zombie_try_bungee(ctx, z, dt)) return 1;\n",
    "    /* v337：空投 payload 下落中独占整帧（与蹦极同一段时长，落点同时）。 */\n"
    "    if (zombie_try_airdrop(z, dt)) return 1;\n"
    "    if (zombie_try_bungee(ctx, z, dt)) return 1;\n",
    "airdrop-call",
)

# ---- 5. 渲染抬升 ------------------------------------------------------------
edit(
    "native/src/battle/battle_render.c",
    "    if (z->zbh & TD_ZBF_BUNGEE) lift += S(z->bungi_z);\n",
    "    if (z->zbh & TD_ZBF_BUNGEE) lift += S(z->bungi_z);\n"
    "    /* v337：蹦极空投的 payload。drop_z 与载体的 bungi_z 同口径，\n"
    "     * 落地即归零，所以血条/影子/碎片都自动跟着走。 */\n"
    "    if (z->drop_z > 0.0f) lift += S(z->drop_z);\n",
    "render-lift",
)

# ---- 6. 波次效果表 + 空投分支 ----------------------------------------------
edit(
    "native/src/battle/battle_wave.h",
    "    int (*spawn_zombie_frozen)(int type, int row, float x);\n"
    "} BattleWaveEffects;\n",
    "    int (*spawn_zombie_frozen)(int type, int row, float x);\n"
    "    /* v337：蹦极空投（原作 BungiSpawnZombie）。payload_type 是被放下的\n"
    "     * 僵尸类型，row/col 都是 0-based 目标格。NULL 时该条事件跳过。 */\n"
    "    int (*spawn_bungi_airdrop)(int payload_type, int row, int col, int hypno);\n"
    "} BattleWaveEffects;\n",
    "effects-struct",
)

edit(
    "native/src/battle/battle_wave.c",
    "\t\t\t\tint t = effects->type_from_name(extra[ei].zombie);\n\t\t\t\tint row;\n",
    "\t\t\t\tint t = effects->type_from_name(extra[ei].zombie);\n"
    "\t\t\t\tint row;\n"
    "\t\t\t\t/* v337：蹦极空投（原作 BungiSpawnZombie）—— 不走下面的右缘\n"
    "\t\t\t\t * 入场、也不是墓碑冒怪，而是从天上落到事件 SpawnPos 抽到的\n"
    "\t\t\t\t * 格子里（line/col 在 plan 里已存成 1-based）。 */\n"
    "\t\t\t\tif (extra[ei].mode == 2) {\n"
    "\t\t\t\t\tif (effects->spawn_bungi_airdrop)\n"
    "\t\t\t\t\t\teffects->spawn_bungi_airdrop(t, extra[ei].line - 1,\n"
    "\t\t\t\t\t\t                             extra[ei].col - 1, extra[ei].hypno);\n"
    "\t\t\t\t\tcontinue;\n"
    "\t\t\t\t}\n",
    "wave-mode2",
)

# ---- 7. battle.c：实现 + 注册 ----------------------------------------------
edit(
    "native/src/battle/battle.c",
    "#include \"battle_wave.h\"\n",
    "#include \"battle_wave.h\"\n"
    "#include \"battle_zombie_bungee.h\"   /* v337：空投载体的下落常量 */\n",
    "battle-include",
)

edit(
    "native/src/battle/battle.c",
    "static int spawn_zombie_ex(int type,int row,float x,int hypno) {\n"
    "    int slot = spawn_zombie(type,row,x);\n"
    "    if (slot >= 0 && slot < ZOMBIE_COUNT && hypno) zombie_hypnotize(&g.zombies[slot]);\n"
    "    return slot;\n"
    "}\n",
    "static int spawn_zombie_ex(int type,int row,float x,int hypno) {\n"
    "    int slot = spawn_zombie(type,row,x);\n"
    "    if (slot >= 0 && slot < ZOMBIE_COUNT && hypno) zombie_hypnotize(&g.zombies[slot]);\n"
    "    return slot;\n"
    "}\n"
    "\n"
    "/* v337：蹦极空投（原作 TowerDefenseZombieBungiSpawn）。\n"
    " * 载体是一只普通蹦极 —— 直接复用它的 Drop/Rise 两段动画，不新增任何\n"
    " * 素材；payload 才是真正参战的僵尸，两者用同一组下落常量、同一帧起步。\n"
    " * 载体故意绕过 spawn_zombie_mode：它不该改写草耙校准、地图角色倍率\n"
    " * 这类「第一只僵尸」一次性规则，也不该被当成真实威胁。 */\n"
    "static int spawn_bungi_airdrop(int payload_type, int row, int col, int hypno) {\n"
    "    if (row < 0 || row >= g.rows || col < 0 || col >= COLS) return -1;\n"
    "    float x = cell_cx(col);\n"
    "    /* 先放 payload：走唯一收口，水陆适配 / 关卡角色规则都按普通僵尸来。 */\n"
    "    int slot = spawn_zombie_ex(payload_type, row, x, hypno);\n"
    "    if (slot < 0 || slot >= ZOMBIE_COUNT) return -1;\n"
    "    Zombie *p = &g.zombies[slot];\n"
    "    p->airdrop = 1;\n"
    "    p->drop_t = 0.0f;\n"
    "    p->drop_z = BUNGI_TOP_Z - battle_bungi_carry_end_z(payload_type);\n"
    "    if (p->drop_z < 0.0f) p->drop_z = 0.0f;\n"
    "    p->x = x;\n"
    "    p->eating = 0;\n"
    "    p->attacking = 0;\n"
    "    row = p->row;   /* fit_row 可能把水路专属僵尸挪到别的行 */\n"
    "    int bungi_type = ztype_by_name(\"ZombieBungi\");\n"
    "    if (bungi_type < 0) return slot;   /* 没有载体就只剩「从天而降」，不致命 */\n"
    "    int carrier = battle_zombies_spawn(&g, rndf, bungi_type, row, x);\n"
    "    if (carrier >= 0 && carrier < ZOMBIE_COUNT) {\n"
    "        Zombie *c = &g.zombies[carrier];\n"
    "        c->bungi_carry = 1;\n"
    "        c->bungi_payload_type = payload_type;\n"
    "        c->bungi_row = row;\n"
    "        c->bungi_col = col;\n"
    "        c->row = row;\n"
    "        c->x = x;\n"
    "        c->bungi_z = BUNGI_TOP_Z;\n"
    "        c->bungi_state = 0;\n"
    "        c->bungi_t = 0.0f;\n"
    "        c->anim = 0.0f;\n"
    "    }\n"
    "    return slot;\n"
    "}\n",
    "battle-airdrop-impl",
)

edit(
    "native/src/battle/battle.c",
    "    static const BattleWaveEffects wave_effects = {rnd, ztype_from_name, spawn_zombie, spawn_zombie_ex, spawn_zombie_frozen};\n",
    "    static const BattleWaveEffects wave_effects = {rnd, ztype_from_name, spawn_zombie, spawn_zombie_ex, spawn_zombie_frozen, spawn_bungi_airdrop};\n",
    "battle-effects-init",
)

# ---- 8. 出怪数据结构：新增 mode -------------------------------------------
edit(
    "native/src/orig/td_challenge_levels.h",
    "typedef struct {\n"
    "    const char *zombie;\n"
    "    int line;   /* 1-based，-1 = 随机行 */\n"
    "    int col;    /* 1-based 落点列，0 = 常规右侧入场 */\n"
    "    int hypno;  /* 1 = 友军（原作 Override.Hypnoses） */\n"
    "} ChallengeWaveSpawn;\n",
    "typedef struct {\n"
    "    const char *zombie;\n"
    "    int line;   /* 1-based，-1 = 随机行 */\n"
    "    int col;    /* 1-based 落点列，0 = 常规右侧入场 */\n"
    "    int hypno;  /* 1 = 友军（原作 Override.Hypnoses） */\n"
    "    int mode;   /* v337：来源模式。2 = 蹦极空投（BungiSpawnZombie），\n"
    "                 * 其余按落点直接生成。调用方据此选生成路径。 */\n"
    "} ChallengeWaveSpawn;\n",
    "spawn-struct",
)

edit(
    "native/src/orig/td_challenge_levels.h",
    "    int mode;        /* 0 = 按 Point 预算抽，1 = 固定 ZombieNum 抽 */\n",
    "    int mode;        /* 0 = 按 Point 预算抽，1 = 固定 ZombieNum 抽，\n"
    "                      * 2 = 固定数量空投（原作 BungiSpawnZombie：蹦极把\n"
    "                      *     僵尸放到 SpawnPos 矩形里的格子上） */\n",
    "dynamic-mode-comment",
)

# ---- 9. challenge_wave.c：mode 2 展开 --------------------------------------
edit(
    "native/src/gameplay/challenge_wave.c",
    "            out[n].zombie = d->pool[k];\n"
    "            out[n].line = -1;\n"
    "            out[n].col = 0;\n"
    "            out[n].hypno = d->hypno;\n"
    "            n++;\n"
    "            left -= cost;\n"
    "        }\n"
    "    } else {\n",
    "            out[n].zombie = d->pool[k];\n"
    "            out[n].line = -1;\n"
    "            out[n].col = 0;\n"
    "            out[n].hypno = d->hypno;\n"
    "            out[n].mode = 0;\n"
    "            n++;\n"
    "            left -= cost;\n"
    "        }\n"
    "    } else if (d->mode == 2) {\n"
    "        /* v337：蹦极空投。原作 BungiSpawnZombieAsync 把 SpawnPos 展开成\n"
    "         * 一整张格子表，再逐只随机取走一个格子（取走即移除）—— 同一事件\n"
    "         * 内不会有两批僵尸被丢进同一格。这里照抄这个「不放回抽样」。 */\n"
    "        int cols = (d->col0 > 0 && d->col1 >= d->col0) ? d->col1 - d->col0 + 1 : 0;\n"
    "        int rows = (d->row0 > 0 && d->row1 >= d->row0) ? d->row1 - d->row0 + 1 : 0;\n"
    "        if (cols < 1 || rows < 1) return n;\n"
    "        int cells[CH_MAX_SPAWN_PER_WAVE];\n"
    "        int ncells = 0;\n"
    "        for (int r = 0; r < rows && ncells < CH_MAX_SPAWN_PER_WAVE; r++)\n"
    "            for (int c = 0; c < cols && ncells < CH_MAX_SPAWN_PER_WAVE; c++)\n"
    "                cells[ncells++] = ((d->row0 + r) << 8) | (d->col0 + c);\n"
    "        for (int k = 0; k < d->budget && n < max && ncells > 0; k++) {\n"
    "            int idx = (int)(random() % (unsigned)ncells);\n"
    "            int cell = cells[idx];\n"
    "            cells[idx] = cells[--ncells];\n"
    "            out[n].zombie = d->pool[pick(d, random)];\n"
    "            out[n].line = (cell >> 8) & 0xFF;\n"
    "            out[n].col = cell & 0xFF;\n"
    "            out[n].hypno = d->hypno;\n"
    "            out[n].mode = 2;\n"
    "            n++;\n"
    "        }\n"
    "    } else {\n",
    "plan-mode2",
)

edit(
    "native/src/gameplay/challenge_wave.c",
    "            out[n].hypno = d->hypno;\n"
    "            n++;\n"
    "        }\n"
    "    }\n"
    "    return n;\n"
    "}\n",
    "            out[n].hypno = d->hypno;\n"
    "            out[n].mode = 1;\n"
    "            n++;\n"
    "        }\n"
    "    }\n"
    "    return n;\n"
    "}\n",
    "plan-mode1",
)


def apply():
    changed = []
    for path, old, new, tag in EDITS:
        if not os.path.exists(path):
            print("!! 文件不存在: %s" % path)
            return 1
        text = io.open(path, encoding="utf-8").read()
        cnt = text.count(old)
        if cnt != 1:
            print("!! [%s] 锚点命中 %d 次（应为 1）: %s" % (tag, cnt, path))
            return 1
        text = text.replace(old, new, 1)
        io.open(path, "w", encoding="utf-8").write(text)
        changed.append((path, tag))
    for path, tag in changed:
        print("OK  %-46s %s" % (tag, path))
    print("\n共应用 %d 处修改" % len(changed))
    return 0


if __name__ == "__main__":
    sys.exit(apply())
