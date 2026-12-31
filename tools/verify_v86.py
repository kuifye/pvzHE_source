"""verify_v86.py —— 三线射手/杨桃多行发射与索敌（v86）静态校验

对照四份权威来源逐项锁死：
  1) pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/src/Lawn/Plant.cpp
       LaunchThreepeater() / FindStarFruitTarget() / StarFruitFire() / Fire()
  2) 同目录 Projectile.cpp 的 MOTION_THREEPEATER 扩散曲线
  3) PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefensePlantThreePeater.cs
       BindCheckRayToGridRow(1,1) / (2,-1)
  4) native/src/orig/td_plant.h 的多路配置（shotCount / offsetLineMask / checkAllLine）
另外校验「出膛行 → 扩散推进 → 碰撞行 → 索敌逐行 → 僵尸侧一致」整条链路，
防止「字段加了但没接上」或「只改了植物侧」。
"""
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / "native" / "src"
CS = ROOT / "PVZ_Hybrid" / "pvz_src_decompiled" / "pvz_src"
XPLAT = ROOT / "pvz原版、杂交版github代码参考" / "ports" / "PVZ-XPLAT-main" / "src" / "Lawn"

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


internal = read(NATIVE / "battle" / "battle_internal.h")
pj_h = read(NATIVE / "battle" / "battle_projectiles.h")
pj_c = read(NATIVE / "battle" / "battle_projectiles.c")
plants_c = read(NATIVE / "battle" / "battle_plants.c")
zombies_c = read(NATIVE / "battle" / "battle_zombies.c")
battle_c = read(NATIVE / "battle" / "battle.c")
plant_h = read(NATIVE / "orig" / "td_plant.h")
cmake = read(ROOT / "native" / "CMakeLists.txt")
render_h = read(NATIVE / "rendering" / "render.h")

# ---- A. 原版 / 杂交版行为依据 ------------------------------------------
print("[A] 原作依据")
plant_cpp = read(XPLAT / "Plant.cpp") if (XPLAT / "Plant.cpp").exists() else ""
proj_cpp = read(XPLAT / "Projectile.cpp") if (XPLAT / "Projectile.cpp").exists() else ""
check("void Plant::LaunchThreepeater()" in plant_cpp,
      "原版 Plant.cpp 有 LaunchThreepeater()")
check(re.search(r"FindTargetZombie\(mRow.*?FindTargetZombie\(rowAbove.*?FindTargetZombie\(rowBelow",
                plant_cpp, re.S) is not None,
      "原版三线对本行+上/下两行分别索敌")
check("MOTION_THREEPEATER" in plant_cpp and "mVelY = -3.0f" in plant_cpp
      and "mVelY = 3.0f" in plant_cpp,
      "原版 Fire() 给上下两颗挂 mVelY=±3.0")
check("mPosY += mVelY" in proj_cpp and "mVelY *= 0.97" in proj_cpp,
      "原版 Projectile.cpp 扩散是指数衰减 vy*=0.97")
check("bool Plant::FindStarFruitTarget()" in plant_cpp and "atan2" in plant_cpp,
      "原版杨桃 FindStarFruitTarget 全场景按角度索敌")
check("void Plant::StarFruitFire()" in plant_cpp
      and plant_cpp.count("mBoard->AddProjectile(mX + 25, mY + 25") >= 1,
      "原版杨桃 5 发从同一点 (mX+25,mY+25) 出膛")
check("for (int i = 0; i < 5; i++)" in plant_cpp,
      "原版杨桃一次发 5 颗")
cs_three = read(CS / "TowerDefensePlantThreePeater.cs")
check("BindCheckRayToGridRow(1, 1)" in cs_three
      and "BindCheckRayToGridRow(2, -1)" in cs_three,
      "杂交版三线把 checkRay 绑到相邻两行")

# ---- B. 数据表：哪些植物是多行 -----------------------------------------
print("[B] 数据表多行配置")
def plant_row(name):
    for line in plant_h.splitlines():
        if line.startswith('\t{ "%s",' % name):
            return line
    return ""


def fields(line):
    m = re.match(r'^\t\{\s*"[^"]+",\s*"[^"]*",(.*)\},\s*$', line)
    return [x.strip() for x in m.group(1).split(',')] if m else []


r3 = fields(plant_row("PlantThreePeater"))
rstar = fields(plant_row("PlantStarfruit"))
rfever = fields(plant_row("PlantFeverStar"))
check(len(r3) >= 21 and r3[18] == "3" and r3[19] == "0x00000005"
      and r3[20] == "1",
      "三线射手 shotCount=3 / offsetLineMask=0x5 / checkAllLine=1")
check(len(rstar) >= 21 and rstar[18] == "5" and rstar[19] == "0x00000000"
      and rstar[20] == "1",
      "杨桃 shotCount=5 / mask=0 / checkAllLine=1")
check(len(rfever) >= 21 and rfever[18] == "5" and rfever[20] == "1",
      "星星（狂热星）同为 5 路全行索敌")
# 统计所有 checkAllLine=1 且 shotCount>1 的植物，确认修复覆盖面
multi = []
for line in plant_h.splitlines():
    if not line.startswith('\t{ "'):
        continue
    f = fields(line)
    if len(f) < 21:
        continue
    try:
        sc, cal = int(f[18]), int(f[20])
    except ValueError:
        continue
    if sc > 1 and cal:
        multi.append(line.split('"')[1])
check(len(multi) >= 3, "数据表里至少 3 株多行全行索敌植物（实测 %d）" % len(multi))

# ---- C. Bullet 字段与常量 ----------------------------------------------
print("[C] Bullet 扩散字段")
bstart = internal.find("typedef struct {", internal.find("BULLET_PC_GROUP_COUNT"))
bend = internal.find("} Bullet;", bstart)
bul = internal[bstart:bend]
for fld in ("int   spread;", "float spread_y0;", "float spread_y1;", "float spread_t;"):
    check(fld in bul, "Bullet 含字段 %s" % fld.strip())
check("#define BULLET_SPREAD_SEC 0.28f" in pj_h,
      "扩散时长常量 0.28s（迅速但可见）")
check("void battle_projectile_advance_spread(Bullet *b, float dt);" in pj_h,
      "推进函数在头文件声明（两条弹道通道共用）")

# ---- D. 推进函数 --------------------------------------------------------
print("[D] 扩散推进")
m = re.search(r"void battle_projectile_advance_spread\(Bullet \*b, float dt\) \{(.*?)\n\}",
              pj_c, re.S)
fn = m.group(1) if m else ""
check(bool(fn), "推进函数有实现")
check("if (!b->spread) return;" in fn, "非扩散弹直接跳过")
check("b->spread_t += dt / BULLET_SPREAD_SEC;" in fn, "按 dt 推进，不依赖固定帧率")
check("1.0f - u * u * u" in fn, "ease-out 曲线（起步快尾巴慢，对齐 vy*=0.97）")
check("b->y = b->spread_y1;" in fn and "b->spread = 0;" in fn,
      "到位后强制收敛到目标行并清 spread")
check(pj_c.count("battle_projectile_advance_spread(b, dt);") == 1,
      "植物弹通道调用一次推进")
check(battle_c.count("battle_projectile_advance_spread(b, dt);") == 1,
      "僵尸弹独立通道也调用一次推进")
# 顺序：跳过 zombie camp 之后才推进（植物弹通道不误处理僵尸弹）
skip = pj_c.find("if (b->camp == BULLET_CAMP_ZOMBIE) continue;")
adv = pj_c.find("battle_projectile_advance_spread(b, dt);", skip)
check(skip >= 0 and adv > skip, "推进排在僵尸弹跳过之后")

# ---- E. 植物侧出膛行 ---------------------------------------------------
print("[E] 出膛行 = 射手所在行")
check("int dir, int proj, float dmg, int butter, int src_row)" in plants_c,
      "fire_bullet_proj 增加 src_row 参数")
check("if (src_row >= 0 && src_row != r && !shot.lob && !shot.track)" in plants_c,
      "仅「目标行 != 射手行」的直线弹挂扩散")
check("b->spread_y0 = cell_shot_y(src_row)" in plants_c,
      "spread_y0 = 射手所在行高度")
check("b->spread_y1 = b->y;" in plants_c, "spread_y1 = 目标行高度")
check("b->y = b->spread_y0;" in plants_c, "实际出膛 y 改为射手行")
check("int src_row, int c," in plants_c, "plant_fire_lane 接收射手行")
check(re.search(r"plant_fire_lane\(ctx, p, row, r, c,", plants_c) is not None,
      "齐射时把射手行 r 传给每一路")
# 所有 fire_bullet_proj 调用都必须带 src_row（10 个参数）
# 只取真正的调用（以 ctx, 开头），排除正则从函数定义处跨行误吃到的片段
def arg_lists(fn_name, src):
    return [c for c in re.findall(fn_name + r"\(([^;]*?)\);", src)
            if c.lstrip().startswith("ctx,")]


calls = arg_lists(r"fire_bullet_proj", plants_c)
bad = [c for c in calls if len(c.split(',')) != 10]
check(len(calls) == 3 and not bad,
      "3 处 fire_bullet_proj 调用都补齐 10 个参数（含 src_row）")
dcalls = arg_lists(r"fire_bullet_dir", plants_c)
check(len(dcalls) == 2 and all(len(c.split(',')) == 7 for c in dcalls),
      "2 处 fire_bullet_dir 调用都补齐 src_row")
ddcalls = arg_lists(r"fire_bullet_dir_dmg", plants_c)
check(len(ddcalls) == 2 and all(len(c.split(',')) == 8 for c in ddcalls),
      "2 处 fire_bullet_dir_dmg 调用都补齐 src_row")

# ---- F. 扩散期碰撞按物理 y 判行 ---------------------------------------
print("[F] 扩散期碰撞")
check("int spreading = b->spread;" in pj_c, "update_straight 区分扩散中")
check("fabsf(cell_shot_y(z->row) - b->y) <= S(CELL_H) * 0.5f" in pj_c,
      "扩散中按当前高度最近的行命中")
check("(z->row == b->row)" in pj_c, "扩散结束后回到按 b->row 判定")
upd = pj_c[pj_c.find("static void update_straight"):]
check("battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE) || !row_ok" in upd,
      "row_ok 接入原有目标闸门，不绕过空中/魅惑过滤")

# ---- G. 索敌覆盖所有可攻击行 -------------------------------------------
print("[G] 多行索敌")
check("int all_line)" in plants_c or "int all_line" in plants_c,
      "plant_shot_lane_has_target 增加 all_line 参数")
mt = re.search(r"static int plant_shot_lane_has_target\(.*?\n\}", plants_c, re.S)
lane_fn = mt.group(0) if mt else ""
check("for (int lane = 0; lane < shot->lanes; lane++)" in lane_fn,
      "逐 lane 打射线")
check("int row = r + shot->lane_off[lane];" in lane_fn,
      "每条射线使用对应 lane 的行号")
check("shot->air_ok, all_line, row" in lane_fn,
      "checkAllLine=1 的植物射线允许命中任意行僵尸")
mt2 = re.search(r"static PlantShotTargets plant_shot_targets\(.*?\n\}", plants_c, re.S)
tgt = mt2.group(0) if mt2 else ""
check("int all_line = shot->wide ? 1 : 0;" in tgt, "wide 语义透传到逐行射线")
check(tgt.count("plant_shot_lane_has_target(ctx, r, c, shot, 1, all_line)") == 1,
      "前方索敌走逐行")
check(tgt.count("plant_shot_lane_has_target(ctx, r, c, shot, -1, all_line)") == 1,
      "后方索敌同样走逐行")
check("zombie_anywhere(ctx, shot->air_ok)" in tgt,
      "追踪弹仍走全屏 zombie_anywhere（不受影响）")
check("float y = cell_shot_y(r);" not in tgt,
      "已删除「只在射手本行打一条水平射线」的旧逻辑")
check("GROUND_RIGHT_S, y, shot->air_ok, 1, r" not in tgt,
      "已删除旧的单射线 wide 分支")
check("LaunchThreepeater" in tgt and "FindStarFruitTarget" in tgt,
      "索敌注释写明原版依据")
check("pb_is_track(type)" in tgt and "shot->can_back" in tgt,
      "保留 track / 前后双向的既有语义")

# ---- H. 僵尸侧一致性 ---------------------------------------------------
print("[H] 植物僵尸三线一致性")
check("int row, int src_row, float target_x, int ally)" in zombies_c,
      "zombie_fire_bullet 接收射手行（v87 追加 ally）")
check("b->spread_y0 = cell_shot_y(src_row)" in zombies_c,
      "僵尸三线也从所在行出膛")
check("zombie_fire_bullet(world, z, d, r, z->row, tx, ally)" in zombies_c,
      "齐射传 z->row 作射手行（v87 追加 ally）")
check("for (int rr = 0; rr < ROWS; ++rr)" in battle_c,
      "僵尸弹扩散期按 y 反算植物格行")

# ---- I. 边界与回归 -----------------------------------------------------
print("[I] 边界与回归")
check("spread" not in cmake and "spread" not in render_h,
      "未新增 app0 贴图 / 未改 CMakeLists（避开三处漏注册白屏坑）")
check("自动生成，勿手改" in plant_h, "orig 数据表未被手改")
check("battle_zombie_bullets_update(&g, dt);" in battle_c,
      "僵尸弹通道仍在 battle_tick 中")
check("battle_projectiles_update" in battle_c, "植物弹通道仍在 battle_tick 中")
check("pb_shot_lane_count(type)" in plants_c, "lane 布局仍源自数据表")
check("static int check_ray_hit(" in plants_c, "射线索敌基础函数保留")

print("\n%d PASS / %d FAIL" % (PASS, FAIL))
sys.exit(1 if FAIL else 0)
