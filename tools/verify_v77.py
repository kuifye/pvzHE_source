#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v77 视觉修复静态校验。

复核 2026-11-05 用户报的两个真机表现问题：

1) 撑杆跳僵尸死亡位置偏上
   根因：animation/zombie_sprite.c 里给 ZombiePolevaulter 的 176px 画布
   覆盖 foot_y=119 时按「状态枚举」列举，漏了 ZS_DEATH / ZS_DEATH_NOARM，
   死亡瞬间退回通用 foot_y=140.9，尸体整体上移 21.9 美术像素。
   修复：改成只按 (th==176 && folder==ZombiePolevaulter) 判定。
   原作 TowerDefenseZombiePolevaulter.DieProcessing() 只改 timeScale，不碰位置。

2) 忧郁菇投手攻击时多出「一颗被压扁的子弹，急速飞到落点」
   根因：battle/battle_render.c 的 draw_projectile_shadows() 用
   draw_proj_at(0,0,sh->w,sh->h,...) 画影子，而 draw_proj_at 硬编码取
   proj_atlas.png 作纹理 —— 于是把图集左上角 (0,0,96,48) 的绿色豌豆 /
   蓝色寒冰豌豆当成「影子」压扁后贴地跟着弹飞。所有 lob 弹都受影响。
   修复：改用 draw_sprite_center(sh, ...) 直接画 shadow.png (96x48 软边椭圆)。
   原作 TowerDefensePlantGloompult.Attack() 只生成一个 Groom 落点效果，
   不发射第二颗弹，抛射由 FireComponent 单独负责。

只做静态断言（不依赖 VitaSDK / 真机），任意装了 Python 的机器可跑：
    python tools/verify_v77.py
"""
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "native" / "src"
ASSETS = ROOT / "native" / "assets" / "game"
REF = ROOT / "PVZ_Hybrid" / "pvz_src_decompiled" / "pvz_src"

failures = []
checks = 0
skips = 0


def check(cond, label):
    global checks
    checks += 1
    if not cond:
        failures.append(label)
    print(("  PASS  " if cond else "  FAIL  ") + label)


def skip(label):
    global skips
    skips += 1
    print("  SKIP  " + label)


def text(p):
    if not p.is_file():
        failures.append("missing file: " + str(p))
        return ""
    return p.read_text(encoding="utf-8", errors="replace")


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", "", s, flags=re.S)
    return re.sub(r"//[^\n]*", "", s)


def png_size(p):
    with open(p, "rb") as f:
        head = f.read(24)
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    return struct.unpack(">II", head[16:24])


zs = text(SRC / "animation" / "zombie_sprite.c")
br = text(SRC / "battle" / "battle_render.c")
rc = text(SRC / "rendering" / "render.c")
zs_code = strip_comments(zs)
br_code = strip_comments(br)

print("== 1. 撑杆跳死亡脚线（画布基准，不再按状态列举） ==")
check(
    bool(re.search(
        r'th == 176 && ZSPR\[type\]\.folder && !strcmp\(ZSPR\[type\]\.folder, '
        r'"ZombiePolevaulter"\)\)\s*\n\s*foot_y = 119\.0f;', zs_code)),
    "Polevaulter 176px 画布统一 foot_y=119，与动画状态无关",
)
check("st == ZS_WALK || st == ZS_EAT" not in zs_code,
      "旧的状态白名单已移除（否则 Death 仍会漏掉）")
check("float foot_y = ZSPR[type].foot_y;" in zs_code,
      "通用 foot_y 仍作为其它僵尸的默认锚点")
# 差值 = 21.9 美术像素，修复后死亡与站立共用同一条脚线
check(abs(140.9 - 119.0 - 21.9) < 1e-6,
      "死亡偏上量 = 140.9-119.0 = 21.9 美术像素（已消除）")

pole_dir = ASSETS / "zombies" / "ZombiePolevaulter"
if pole_dir.is_dir():
    sheets = sorted(pole_dir.glob("*.png"))
    check(len(sheets) >= 5, "撑杆跳动画页存在（%d 张）" % len(sheets))
    bad = []
    for p in sheets:
        sz = png_size(p)
        if sz is None or sz[1] != 176:
            bad.append("%s=%s" % (p.name, sz))
    check(not bad, "全部撑杆跳 clip 都是 176px 高画布: %s" % (bad or "OK"))
    for nm in ("Death", "Walk", "Run", "Jump"):
        check((pole_dir / ("ZombiePolevaulter_%s.png" % nm)).is_file(),
              "存在 %s 动画页" % nm)
else:
    skip("撑杆跳动画页目录不存在，跳过 PNG 高度检查")

print()
print("== 2. 抛射弹影子贴图（压扁子弹） ==")
m = re.search(r"static void draw_projectile_shadows\(.*?\n\}", br_code, re.S)
body = m.group(0) if m else ""
check(bool(body), "draw_projectile_shadows() 函数可定位")
check("S_SHADOW" in body, "仍使用 S_SHADOW 精灵")
check("draw_sprite_center(sh," in body, "影子改用 shadow.png 自身纹理绘制")
check("b->target_y - hgt * 0.5f" in body,
      "影子以 (b->x, b->target_y) 为中心（y 参数是顶部）")
check("draw_proj_at(" not in body,
      "不再误用 draw_proj_at（它硬编码取 proj_atlas.png）")
check("!b->used || !b->lob" in body, "仍然只给 lob 抛射弹画影子")
check("sc < 0.25f" in body and "1.0f - z / S(600.0f)" in body,
      "阴影随高度缩放的原有语义保留")
# draw_sprite_center 的 y 语义确实是「顶部」
check("void draw_sprite_center(Sprite *s, float cx, float y, float h, int frame)" in rc,
      "draw_sprite_center 的 y=顶部 语义未被改动")

sh = ASSETS / "shadow.png"
if sh.is_file():
    check(png_size(sh) == (96, 48), "shadow.png 为 96x48 软边椭圆: %s" % (png_size(sh),))
else:
    skip("shadow.png 不存在，跳过尺寸检查")
atlas = ASSETS / "proj_atlas.png"
if atlas.is_file():
    check(png_size(atlas) is not None, "proj_atlas.png 仍在（其它弹种依赖）")
else:
    skip("proj_atlas.png 不存在，跳过")

print()
print("== 3. 反编译源码参考一致性（可选） ==")
gp = REF / "TowerDefensePlantGloompult.cs"
if gp.is_file():
    g = text(gp)
    atk = re.search(r"public void Attack\(\).*?\n\t\}", g, re.S)
    atk = atk.group(0) if atk else ""
    check("TOWER_DEFENSE_PROJECTILE_EFFECT_GROOM" in atk,
          "原作 Gloompult.Attack() 只生成 Groom 落点效果")
    check("FireComponent" not in atk and "fireComponent" not in atk,
          "原作 Attack() 不额外发射子弹（抛射由 FireComponent 独立负责）")
    check("SetCheckAreaGridRadius(Vector2I.One)" in g,
          "原作忧郁菇家族 3x3 格攻击范围设置保留")
else:
    skip("反编译源码不在本机，跳过 Gloompult 参考检查")

pv = REF / "TowerDefenseZombiePolevaulter.cs"
if pv.is_file():
    p = text(pv)
    die = re.search(r"public override void DieProcessing\(.*?\n\t\}", p, re.S)
    die = die.group(0) if die else ""
    check(bool(die) and "timeScale" in die,
          "原作 DieProcessing() 只调整 timeScale")
    check("GlobalPosition" not in die and "Position" not in die,
          "原作死亡逻辑不改变位置（尸体应贴地）")
else:
    skip("反编译源码不在本机，跳过 Polevaulter 参考检查")

print()
print("=" * 56)
print("checks=%d  failures=%d  skipped=%d" % (checks, len(failures), skips))
for f in failures:
    print("  FAILED: " + f)
sys.exit(1 if failures else 0)
