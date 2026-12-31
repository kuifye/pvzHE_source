"""verify_v85.py —— 植物僵尸远程开火机制（v85）静态校验

对照三份权威来源逐项锁死：
  1) PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefenseZombie*.cs
     fireInterval / fireNum / projectileName（含 Imp 系的私有字段写法）
  2) work/pck_extract/Asset/Config/Projectile/**/*.tres 的 baseDamage
  3) native/src/orig/td_plant.h 的 TD_PROJECTILES（弹种必须有图元）
     native/src/orig/td_zombie.h 的 TD_ZOMBIE_DEFS（僵尸名必须存在）
另外校验发射/弹道/阵营过滤/接入顺序的完整链路，防止「表加了但没接上」。
"""
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / "native" / "src"
CS = ROOT / "PVZ_Hybrid" / "pvz_src_decompiled" / "pvz_src"
PCK = ROOT / "work" / "pck_extract"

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


def read(p):
    return io.open(str(p), encoding="utf-8", errors="replace").read()


policy = read(NATIVE / "battle" / "zombie_fire_policy.h")
internal = read(NATIVE / "battle" / "battle_internal.h")
zsrc = read(NATIVE / "battle" / "battle_zombies.c")
bsrc = read(NATIVE / "battle" / "battle.c")
psrc = read(NATIVE / "battle" / "battle_projectiles.c")
plant_h = read(NATIVE / "orig" / "td_plant.h")
zombie_h = read(NATIVE / "orig" / "td_zombie.h")

# ---- 解析数据表 ---------------------------------------------------------
rows = []
for line in policy.splitlines():
    m = re.match(r'\s*\{\s*"([^"]+)",\s*"([^"]+)",\s*([0-9.]+)f,\s*(\d+),\s*(\d+),\s*'
                 r'([0-9.]+)f,\s*([0-9.]+)f,\s*(\d+),\s*(\d+),\s*(\d+)\s*\}', line)
    if m:
        rows.append(dict(zombie=m.group(1), proj=m.group(2), interval=float(m.group(3)),
                         burst=int(m.group(4)), spread=int(m.group(5)), dmg=float(m.group(6)),
                         speed=float(m.group(7)), lob=int(m.group(8)),
                         aoe=int(m.group(9)), frozen=int(m.group(10))))
by_name = {r["zombie"]: r for r in rows}

print("== 数据表 ==")
check(len(rows) == 20 and len(by_name) == 20, "20 种植物僵尸开火参数、名字不重复")
check(all(r["interval"] > 0 and r["burst"] >= 1 and r["dmg"] > 0 for r in rows),
      "间隔/连发/伤害均为合法正值")
check("ZOMBIE_FIRE_BURST_GAP 0.14f" in policy, "连发间隔常量存在")

projectiles = set(re.findall(r'^\s*\{\s*"([^"]+)",\s*-?\d+,\s*\d+', plant_h, re.M))
check(all(r["proj"] in projectiles for r in rows),
      "所有弹种都在 TD_PROJECTILES 里有 proj_atlas 图元")
zdefs = set(re.findall(r'^\s*\{\s*"(Zombie[^"]+)",', zombie_h, re.M))
check(all(r["zombie"] in zdefs for r in rows), "所有僵尸名都在 TD_ZOMBIE_DEFS 里")

# ---- 与反编译 C# 逐项对照 ----------------------------------------------
print("== 反编译 C# 参数对照 ==")
GATLING = {"ZombieNormalGatlingPea", "ZombieDiggerGatlingPea",
           "ZombieDolphinriderGatlingPea", "ZombieZamboniGatlingPea"}
bad_int, bad_num, bad_proj, missing = [], [], [], []
for r in rows:
    f = CS / ("TowerDefense" + r["zombie"] + ".cs")
    if not f.exists():
        missing.append(r["zombie"])
        continue
    s = read(f)
    fi = re.search(r'(?:double fireInterval|_fireInterval)\s*=\s*([0-9.]+)', s)
    fn = re.search(r'(?:int fireNum|_fireNum)\s*=\s*([0-9]+)', s)
    pn = re.search(r'(?:string projectileName|_projectileName)\s*=\s*"([^"]+)"', s)
    if fi and abs(float(fi.group(1)) - r["interval"]) > 1e-6:
        bad_int.append((r["zombie"], fi.group(1), r["interval"]))
    if fn and int(fn.group(1)) != r["burst"] and r["zombie"] not in GATLING:
        bad_num.append((r["zombie"], fn.group(1), r["burst"]))
    if pn:
        src = pn.group(1)
        # 原作名 Corn 在 proj_atlas 里登记为 Kernal（同一图元），其余必须一致
        want = "Kernal" if src == "Corn" else src
        if want != r["proj"]:
            bad_proj.append((r["zombie"], src, r["proj"]))

check(not missing, "每个表项都能找到对应反编译类" + (str(missing) if missing else ""))
check(not bad_int, "fireInterval 与反编译一致" + (str(bad_int) if bad_int else ""))
check(not bad_num, "fireNum 与反编译一致（GatlingPea 系资源层四连发除外）" +
      (str(bad_num) if bad_num else ""))
check(not bad_proj, "projectileName 与反编译一致（Corn->Kernal 唯一映射）" +
      (str(bad_proj) if bad_proj else ""))
check(all(by_name[n]["burst"] == 4 for n in GATLING), "四种加特林豌豆均为 4 连发")
check(by_name["ZombieImpPeashooterZ"]["proj"] == "ZombiePea" and
      by_name["ZombieNormalPeaShooter"]["proj"] == "Pea",
      "僵尸豌豆小鬼用 ZombiePea、普通豌豆僵尸用 Pea（C# 明确区别）")

# ---- 伤害与弹种配置 ----------------------------------------------------
print("== .tres 伤害 / 特殊行为 ==")
expected_dmg = {"ZombiePea": 40.0, "Cabbage": 40.0, "Melon": 80.0, "WinterMelon": 80.0}
for pj, val in expected_dmg.items():
    check(all(r["dmg"] == val for r in rows if r["proj"] == pj),
          "%s = %.0f（.tres baseDamage）" % (pj, val))
check(all(r["dmg"] == 20.0 for r in rows
          if r["proj"] in {"Pea", "SnowPea", "Star", "Kernal", "Puff"}),
      "Pea/SnowPea/Star/Kernal/Puff = 20（基类默认）")
check(by_name["ZombieNormalThreePeater"]["spread"] == 1,
      "三线射手 = 本行 + 上下各一行（BindCheckRayToGridRow）")
check(all(by_name[n]["lob"] == 1 for n in
          ["ZombieNormalCabbagepult", "ZombieNormalCornpult",
           "ZombieNormalMelonpult", "ZombieNormalWinterMelon"]),
      "四种投手走抛射弹道")
check(all(by_name[n]["aoe"] == 1 for n in
          ["ZombieNormalMelonpult", "ZombieNormalWinterMelon"]) and
      by_name["ZombieNormalCabbagepult"]["aoe"] == 0,
      "西瓜/冰瓜落地溅射，卷心菜单体")
check(all(by_name[n]["frozen"] == 1 for n in
          ["ZombieNormalSnowPea", "ZombieNormalIcenut",
           "ZombieNormalIceTallnut", "ZombieNormalWinterMelon"]),
      "寒冰弹标记 frozen（蓝色 splat）")

# ---- 发射链路 ----------------------------------------------------------
print("== 发射链路 ==")
for fld in ["fire_id", "fire_cd", "fire_burst", "fire_burst_t"]:
    check(re.search(r'\b%s\s*;' % fld, internal) is not None, "Zombie 新增字段 " + fld)
check("#include \"zombie_fire_policy.h\"" in zsrc, "battle_zombies.c 引入参数表")
check("z->fire_id = zombie_fire_index(d->name) + 1;" in zsrc, "spawn 时缓存开火类型")
check("z->fire_cd = random_float" in zsrc, "spawn 初相位随机错峰")
_lf = zsrc.find("zombie_try_fire(ctx, z, dt);")
_lc = zsrc.find("zombie_update_cherry(ctx, z, dt);")
_lh = zsrc.find("if (zombie_try_hypnotized(ctx, z, dt, spd)) return 0;")
check(0 < _lc < _lf < _lh,
      "zombie_try_fire 接在独占分支之前、与啃食并行（v87 顺序）")
check("b->camp  = ally ? BULLET_CAMP_PLANT : BULLET_CAMP_ZOMBIE;" in zsrc and
      "b->dir   = ally ? 1 : -1;" in zsrc,
      "敌军子弹 camp=zombie 朝左；v87 友军子弹 camp=plant 朝右")
check("b->ptype = ptype;" in zsrc and "zombie_projectile_index" in zsrc,
      "弹种按名字映射 TD_PROJECTILES 下标")
check("b->aoe   = d->aoe;" in zsrc and "b->lob = 1;" in zsrc,
      "抛射与溅射参数写入弹丸")
check("zombie_fire_row_target" in zsrc and "plant_is_zombie_target(q->type)" in zsrc,
      "按 FireComponent.CheckRayTarget 口径索敌（排除漂浮植物）")
check("ZOMBIE_FIRE_BURST_GAP" in zsrc and "z->fire_burst--" in zsrc,
      "一轮多连发按间隔逐发吐出")
for guard in ["z->hypno", "z->dying", "z->freeze > 0.0f", "TD_ZBF_BUNGEE"]:
    check(guard in zsrc, "状态闸门 " + guard)

# ---- 命中链路 ----------------------------------------------------------
print("== 命中链路 ==")
check("static void battle_zombie_bullets_update(Game *w, float dt)" in bsrc,
      "battle.c 有独立的僵尸阵营弹更新")
tick = bsrc[bsrc.find("static void battle_tick"):]
check("battle_zombie_bullets_update(&g, dt);" in tick, "battle_tick 调用它")
i_z = tick.find("battle_zombies_update(&g")
i_zb = tick.find("battle_zombie_bullets_update(&g")
i_pj = tick.find("battle_projectiles_update(")
check(i_z >= 0 and i_zb > i_z and i_pj > i_zb,
      "顺序：僵尸更新 -> 僵尸弹 -> 植物弹")
check("if (b->camp == BULLET_CAMP_ZOMBIE) continue;" in psrc,
      "纯弹道模块跳过僵尸弹（不会误打僵尸）")
check("b->camp != BULLET_CAMP_PLANT" in bsrc, "保护伞只反弹植物阵营弹")
check("pb_death_explode" in bsrc and "battle_plants_death_spawn" in bsrc and
      "p->shield_hp -= dmg" in bsrc,
      "命中植物复用护盾/亡语/死亡生成钩子")
check("projectile_impact(b);" in bsrc and "b->used = 0;" in bsrc,
      "命中特效 + 弹丸回收")
check("b->dmg * 0.25f" in bsrc, "西瓜落点 25% 溅射")
check("BuffIceSpeedDown" in bsrc, "寒冰弹对植物减速的缺口已如实注释")

# ---- 不引入新资源 ------------------------------------------------------
print("== 资源与既有链路 ==")
cmake = read(ROOT / "native" / "CMakeLists.txt")
render_c = read(NATIVE / "rendering" / "render.c")
check("S_SPLAT_ZOMBIEPEA" in render_c and "ZombiePeaSplats.png" in render_c,
      "僵尸豌豆命中贴图早已注册（无需新增 app0 贴图）")
check("zombie_fire" not in cmake, "CMakeLists 未新增源文件/贴图")
check("ZombiePea" in plant_h, "ZombiePea 弹种图元存在")

print("\n%d PASS / %d FAIL" % (PASS, FAIL))
sys.exit(1 if FAIL else 0)
