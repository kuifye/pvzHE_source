"""verify_v87.py —— 「生产被魅惑僵尸」机制（Z 系列植物）静态校验

对照权威来源逐项锁死：
  1) PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefensePlant*Z.cs
     每 25s 的 SpawnZombie()、各自 CreateCharacter 的僵尸名、Rise(2.5)、
     Hypnoses()；只有 PlantWallnutZ 有 DestroySet() 的死亡巨人。
  2) TowerDefenseCharacterBuffHypnoses.cs:207 Enter()
     Hypnoses 的真实语义 = camp ZOMBIE -> PLANT + ApplyCharacterFacingSign(-1)，
     即变成友军打僵尸，不是「掉头离场」。
  3) native 侧全链路：召唤表 -> 计时 -> 出土 -> 友军啃食/开火 -> 阵营过滤。
"""
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / "native" / "src"
CS = ROOT / "PVZ_Hybrid" / "pvz_src_decompiled" / "pvz_src"

PASS = 0
FAIL = 0


def check(cond, label):
    global PASS, FAIL
    if cond:
        PASS += 1
        print("  PASS  " + label)
    else:
        FAIL += 1
        print("  FAIL  " + label)


def info(label):
    print("  INFO  " + label)


def read(p):
    return io.open(str(p), encoding="utf-8", errors="replace").read()


beh = read(NATIVE / "gameplay" / "plant_behavior.c")
beh_h = read(NATIVE / "gameplay" / "plant_behavior.h")
ov = read(NATIVE / "gameplay" / "plant_behavior_overrides.h")
plants = read(NATIVE / "battle" / "battle_plants.c")
actions = read(NATIVE / "battle" / "battle_actions.c")
zombies = read(NATIVE / "battle" / "battle_zombies.c")
internal = read(NATIVE / "battle" / "battle_internal.h")
battle_c = read(NATIVE / "battle" / "battle.c")
proj_c = read(NATIVE / "battle" / "battle_projectiles.c")
policy_c = read(NATIVE / "battle" / "battle_projectile_policy.c")
world_c = read(NATIVE / "battle" / "battle_world.c")
plant_h = read(NATIVE / "orig" / "td_plant.h")
zombie_h = read(NATIVE / "orig" / "td_zombie.h")
cmake = read(ROOT / "native" / "CMakeLists.txt")

wallnut = read(CS / "TowerDefensePlantWallnutZ.cs")
hypbuff = read(CS / "TowerDefenseCharacterBuffHypnoses.cs")

# ---- 1. 原作依据 --------------------------------------------------------
print("== 原作依据（反编译 C#） ==")
check('Run("Spawn", 25.0)' in wallnut and 'timerName == "Spawn"' in wallnut,
      "WallnutZ.cs：25s 计时器 Timeout(\"Spawn\") -> SpawnZombie()")
check('CreateCharacter("ZombieNormalWallnut"' in wallnut,
      "WallnutZ.cs:116：生成的僵尸是 ZombieNormalWallnut")
check('towerDefenseCharacter.Rise(2.5)' in wallnut and 'towerDefenseCharacter.Hypnoses()' in wallnut,
      "WallnutZ.cs：Rise(2.5) 出土 + Hypnoses() 魅惑")
check('GetPacketConfig("ZombieGargantuar")' in wallnut and 'public override void DestroySet()' in wallnut,
      "WallnutZ.cs:144 DestroySet：死亡再生成 ZombieGargantuar")
check('0.5).From(' in wallnut and 'zombie.Hypnoses()' in wallnut,
      "WallnutZ.cs：巨人 0.5s 缩放登场后 Walk，并同样被魅惑")
check('if (over)' in wallnut and 'over = true;' in wallnut,
      "WallnutZ.cs：over 防重（死亡钩子只触发一次）")

check('character.camp = TowerDefenseEnum.CHARACTER_CAMP.PLANT' in hypbuff,
      "BuffHypnoses.Enter()：camp ZOMBIE -> PLANT（友军，不是离场）")
check('ApplyCharacterFacingSign(-1f)' in hypbuff and
      'RefreshGroundMoveDirectionCache()' in hypbuff,
      "BuffHypnoses.Enter()：反向朝向 + 按新阵营刷新索敌")

# ---- 2. Z 系列召唤清单（从 C# 自动提取，与 native 表逐条对照） ----------
print("== Z 系列召唤清单 ==")
cs_map = {}
for p in sorted(CS.glob("TowerDefensePlant*Z.cs")):
    s = read(p)
    if 'SpawnZombie' not in s or 'Run("Spawn", 25.0)' not in s:
        continue
    name = p.stem[len("TowerDefense"):]
    m = re.search(r'CreateCharacter\("([^"]+)"', s)
    if m:
        cs_map[name] = m.group(1)
check(len(cs_map) == 9, "反编译源码里恰好 9 株 Z 植物带 25s SpawnZombie（含 WallnutZ）")
for k in sorted(cs_map):
    info("C# %-24s -> %s" % (k, cs_map[k]))

check('PlantBowlingWallnutZ' not in cs_map,
      "保龄球坚果 Z 是碰撞触发生成巨人，不属于 25s 周期召唤族")
check(sum(1 for p in CS.glob("TowerDefensePlant*Z.cs") if 'DestroySet' in read(p)) == 1,
      "只有 1 株 Z 植物 override 了 DestroySet（=WallnutZ）")

# ---- 3. native 召唤表 ---------------------------------------------------
print("== native 召唤表 ==")
tbl = re.search(r'static const AllySpawnDef ALLY_SPAWN_DEFS\[\] = \{(.*?)\n\};', beh, re.S)
check(tbl is not None, "ALLY_SPAWN_DEFS 表存在")
rows = []
if tbl:
    for line in tbl.group(1).splitlines():
        m = re.match(r'\s*\{\s*"([^"]+)",\s*"([^"]+)",\s*(\d+),\s*([0-9.]+)f\s*\}', line)
        if m:
            rows.append((m.group(1), m.group(2), int(m.group(3)), float(m.group(4))))
by_plant = {r[0]: r for r in rows}
check(len(rows) == 9 and len(by_plant) == 9, "native 表 9 条、植物名不重复")
check({r[0]: r[1] for r in rows} == cs_map,
      "native 表 9 条映射与反编译 C# 的 CreateCharacter 名逐条一致")
check(all(r[3] == 2.5 for r in rows), "9 条 rise 全为 2.5s（Rise(2.5)）")
check([r[0] for r in rows if r[2] == 1] == ["PlantWallnutZ"],
      "death_gargantuar 只挂在 PlantWallnutZ")

zdefs = set(re.findall(r'^\t\{ "([^"]+)",', zombie_h, re.M))
missing_z = [r[1] for r in rows if r[1] not in zdefs]
check(not missing_z, "9 个召唤僵尸名都在 td_zombie.h（缺失: %s）" % missing_z)
check("ZombieGargantuar" in zdefs, "死亡巨人 ZombieGargantuar 在 td_zombie.h")

pdefs = set(re.findall(r'^\t\{ "([^"]+)",', plant_h, re.M))
present = [r[0] for r in rows if r[0] in pdefs]
check("PlantWallnutZ" in present and "PlantGatlingPeaZ" in present,
      "数据表已收录的 WallnutZ / GatlingPeaZ 都在召唤表里")
info("数据表尚未收录 %d 株：%s（属上游卡池缺口，非本次改动）" %
     (9 - len(present), ", ".join(sorted(set(by_plant) - set(present)))))

for fn in ("pb_is_ally_spawn", "pb_ally_zombie_name", "pb_ally_rise_time",
           "pb_ally_death_gargantuar"):
    check(re.search(r'\b' + fn + r'\(int type\)', beh) is not None and
          re.search(r'\b' + fn + r'\(int type\);', beh_h) is not None,
          "%s 实现 + 头文件声明齐全" % fn)
check("ally_spawn_of(type) != NULL" in beh and "PBOV_ALLY_SPAWN" in beh,
      "pb_is_ally_spawn 走查表 + 保留旧 PBOV 兼容")
check(len(re.findall(r'\{ "PlantWallnutZ"[^\n]*PBOV_ALLY_SPAWN', ov)) == 1,
      "overrides 表里 PBOV_ALLY_SPAWN 仍只挂 WallnutZ（旧写法不回潮）")

# ---- 4. 植物侧：计时 / 生成 / 死亡钩子 ----------------------------------
print("== 植物侧链路 ==")
check("pb_is_ally_spawn(p->type) ? 25.0f : 0.0f" in actions,
      "落地即装 25s 生成计时")
check(re.search(r'p->spawn_timer <= 0\.0f\)[\s\S]{0,220}?p->spawn_timer = 25\.0f;', plants) is not None,
      "到点重置 25s（原作 Timeout 后 Run(\"Spawn\", 25.0)）")
check("pb_ally_zombie_name(p->type)" in plants and "pb_ally_rise_time(p->type)" in plants,
      "周期召唤按植物类型取映射僵尸 + Rise 时长")
check("p->freeze <= 0.0f" in plants,
      "植物冻结时跳过本轮生成（对应 sprite.pause 早退）")
check(re.search(r'z->hypno = 1;\s*z->rise_t = rise;', plants) is not None,
      "生成即设 hypno=1 + rise_t（原作 Hypnoses + Rise）")
check("pb_ally_death_gargantuar(p->type)" in plants and
      'spawn_ally_zombie(ctx, "ZombieGargantuar", r, c, 0.5f)' in plants,
      "死亡巨人只给 WallnutZ，0.5s 缩放登场")
check("if (pb_is_ally_spawn(p->type)) spawn_ally_zombie" not in plants,
      "旧的全族死亡送巨人写法已移除")
check(len(re.findall(r'spawn_ally_zombie\(ctx,', plants)) == 2,
      "spawn_ally_zombie 只有「周期召唤 / 死亡钩子」两个调用点")

# ---- 5. 友军僵尸：真正参战 ----------------------------------------------
print("== 友军僵尸战斗行为 ==")
check(re.search(r'static int zombie_try_hypnotized\(BattleZombiesContext \*ctx', zombies) is not None,
      "zombie_try_hypnotized 拿到 ctx（能调用伤害回调）")
check("if (!z->hypno) return 0;" in zombies, "只作用于被魅惑僵尸")
check("damage_zombie(foe, hurt)" in zombies and "zombie_attack_damage(z, dt)" in zombies,
      "友军对敌方僵尸走同一套攻击计时（v88 起含巨人砸击事件帧）")
check("!t->used || t == z || t->dying || t->air" in zombies and
      "!zombie_are_hostile(z, t)" in zombies,
      "索敌排除自己 / 同阵营 / 死亡 / 空中单位")
check("zombie_underground_hidden(t) || zombie_bungi_hidden(t)" in zombies,
      "索敌排除地下 / 蹦极悬空（与植物弹口径一致）")
check("d > S(34.0f)" in zombies and "z->eating = 1" in zombies,
      "接触框内停下啃食")
check("battle_offscreen_right_limit()" in zombies and "z->used = 0" in zombies and
      "v122" in zombies and "LAWN_RIGHT_S + 40.0f) z->used" not in zombies,
      "v122：清完一路走到完全出屏才离场（旧 LAWN_RIGHT_S+40 会半身消失）")
check("掉头直接走掉" in zombies and "v38~v86" in zombies,
      "代码注释明确记录了旧的错误简化")

# ---- 6. 友军射手：朝右打僵尸 --------------------------------------------
print("== 友军射手开火 ==")
check("static int zombie_ally_row_target(" in zombies and
      "t->x <= zx + S(12.0f)" in zombies,
      "新增友军索敌：同行、右侧、最近的敌方僵尸")
check("int ally = z->hypno ? 1 : 0;" in zombies,
      "zombie_try_fire 不再一律否决 hypno，改为区分阵营")
check("if (z->dying || z->hypno" not in zombies,
      "旧的 `|| z->hypno` 禁止开火已移除")
check("z->rise_t > 0.0f" in zombies,
      "出土演出期间不开火")
check("b->camp  = ally ? BULLET_CAMP_PLANT : BULLET_CAMP_ZOMBIE" in zombies and
      "b->dir   = ally ? 1 : -1" in zombies,
      "友军弹归植物阵营且朝右；敌军弹归僵尸阵营朝左")
check("z->x + (ally ? S(30.0f) : -S(30.0f))" in zombies,
      "友军弹从嘴的右侧出膛")
check("zombie_fire_volley(ctx->world, z, d, ally)" in zombies and
      "zombie_fire_bullet(world, z, d, r, z->row, tx, ally)" in zombies,
      "齐射与单发链路都透传 ally")
check(re.search(r'ally \? zombie_ally_row_target[\s\S]{0,160}?zombie_fire_row_target', zombies) is not None,
      "冷却判定的索敌也按 ally 分流")

lo = zombies.find("if (zombie_try_rising(z, dt)) return 0;")
lf = zombies.find("zombie_try_fire(ctx, z, dt);")
lh = zombies.find("if (zombie_try_hypnotized(ctx, z, dt, spd)) return 0;")
check(0 < lo < lf < lh,
      "主循环顺序：出土演出 -> 开火 -> 魅惑友军推进（啃食/行走）")

# ---- 7. 阵营隔离（友军不被己方误伤） ------------------------------------
print("== 阵营隔离 ==")
check("!z->hypno" in policy_c, "植物弹索敌排除被魅惑僵尸")
check("z->hypno" in world_c, "割草机排除被魅惑僵尸")
check("b->camp != BULLET_CAMP_ZOMBIE) continue" in battle_c or
      "b->camp != BULLET_CAMP_ZOMBIE" in battle_c,
      "battle.c 独立通道只处理僵尸阵营弹（友军弹不被误结算）")
check("if (b->camp == BULLET_CAMP_ZOMBIE) continue;" in proj_c,
      "battle_projectiles.c 跳过僵尸阵营弹，友军植物弹正常走植物弹结算")
check("b->dir > 0 ? z->x < hit->x : z->x > hit->x" in proj_c,
      "直线弹按前进方向取最靠前目标（dir=+1 的友军弹能命中右侧僵尸）")

# ---- 8. 资源约束 --------------------------------------------------------
print("== 资源 / 构建约束 ==")
check("zombies_won.png" in cmake and "shadow.png" in cmake,
      "CMakeLists 既有贴图注册未被 SMB 并发编辑覆盖")
check("scene_modes.c" in cmake, "既有源文件注册完整")
info("本次未新增 .c 文件、未新增贴图、未改 CMakeLists")

print("\n== 结果 ==")
print("PASS=%d FAIL=%d" % (PASS, FAIL))
sys.exit(1 if FAIL else 0)
