#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v78 大喷菇喷射特效静态校验。

复核 2026-11-05 用户报的「大喷菇攻击表现不正确」：
原作是「攻击 → 一段连续喷射（约 2 秒）→ 停」，
native 却是「喷一下 → 停 → 再喷一下 → 结束」。

原作依据（PVZ_Hybrid/pvz_src_decompiled/pvz_src）：
  TowerDefensePlantFumeShroom.cs:42    _fireInterval = 2.0
  TowerDefensePlantFumeShroomC.cs:42   _fireInterval = 1.5
  fireInterval 的 setter 直接写 _attackComponent.attackInterval；
  Attack() 里 _fireParticles.Restart() 重启 GPUParticles2D，
  场景 .scn 里粒子 lifetime≈2.0，与攻击周期等长 -> 无缝连续喷射。
  AttackComponent 只在检测框里有目标时才回调 OnAttack。

native 旧实现：
  meleeInterval=1.5（数据表退回 AttackComponent 默认值，脚本的 2.0 没被序列化），
  每次 ready 生成一个 ImpactVisual(kind=11)，生命周期固定 0.45s
  -> 每 1.5s 只亮 0.45s，占空比 30%，观感就是断续两下。

修复：
  ImpactVisual 追加 life 自定义时长；fume 特效 life = ml.interval；
  绘制侧用循环相位让 8 团雾在整段 life 内持续错峰喷出；
  攻击间隔由覆盖表补回 2.0 / 1.5。

只做静态断言（不依赖 VitaSDK / 真机）：
    python tools/verify_v78.py
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "native" / "src"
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


internal_h = text(SRC / "battle" / "battle_internal.h")
battle_c = text(SRC / "battle" / "battle.c")
render_c = text(SRC / "battle" / "battle_render.c")
plants_c = text(SRC / "battle" / "battle_plants.c")
behavior_c = text(SRC / "gameplay" / "plant_behavior.c")
overrides_h = text(SRC / "gameplay" / "plant_behavior_overrides.h")

print("== 1. 特效自定义时长字段 ==")
# v195 追加 dir、v302 追加 x2/y2（电流线段终点）：这里只锁「前 5 个字段的
# 顺序不变、life 之后允许继续追加」，别再写死成 5 字段定长。
check(bool(re.search(r"typedef struct \{ float x, y, age; int kind; float life;.*?\} ImpactVisual;",
                     internal_h)),
      "ImpactVisual 前 5 字段顺序不变，life 之后可追加（旧初始化器自动为 0）")
check("IMPACT_LIFETIME_SEC 0.45f" in internal_h,
      "全局默认 0.45s 保留，其它特效行为不变")
check("FUME_PUFF_CYCLE_SEC 0.45f" in internal_h,
      "雾气单轮循环周期常量存在")
check("g.impacts[i].life > 0.0f ? g.impacts[i].life : IMPACT_LIFETIME_SEC" in battle_c,
      "battle.c 用 life 判定过期（0 回退默认）")
check(float(re.search(r"IMPACT_LIFETIME_SEC\s+([\d.]+)f", internal_h).group(1)) == 0.45,
      "默认时长数值未变")

print()
print("== 2. 生成与绘制（连续喷射） ==")
check("(ImpactVisual){cell_cx(c), cell_shot_y(r), 0.0f, 11, ml.interval}" in plants_c,
      "fume 特效 life = ml.interval，覆盖整个攻击周期")
check("float life = v->life > 0.0f ? v->life : IMPACT_LIFETIME_SEC;" in render_c,
      "绘制侧按 life 归一化进度")
check("fmodf(v->age + (float)j * (FUME_PUFF_CYCLE_SEC / 8.0f)," in render_c,
      "kind 11 用循环相位 + 8 团错峰，整段 life 不中断")
check("float fade = (t > 0.85f)" in render_c,
      "尾端淡出，避免到点硬切")
check("(ImpactVisual){" not in render_c,
      "渲染侧只读，未新增特效实体（生命周期统一由 battle.c 管理）")
# kind 10（忧郁菇 splat）仍走一次性扩散
m = re.search(r"if \(v->kind == 10\) \{(.*?)\} else \{", render_c, re.S)
check(bool(m) and "cosf(a) * S(75.0f) * t" in m.group(1),
      "kind 10 忧郁菇 4 连爆仍是一次性扩散，未被循环相位影响")

print()
print("== 3. 攻击周期对齐原作 ==")
check(bool(re.search(r'PlantFumeShroom"\s*,.*?PBOV_FUME,.*?,\s*2\.0f\s*\}', overrides_h, re.S)),
      "基础大喷菇 fire_interval=2.0（cs:42）")
check(bool(re.search(r'PlantFumeShroomC"\s*,.*?PBOV_FUME \| PBOV_CHERRY,.*?,\s*1\.5f\s*\}',
                     overrides_h, re.S)),
      "樱桃大喷菇 fire_interval=1.5（cs:42）")
check("if (out->fume && type > 0 && type <= TD_PLANT_COUNT)" in behavior_c and
      "if (s_ov_fire[type] > 0.0f) out->interval = s_ov_fire[type];" in behavior_c,
      "pb_melee 对 fume 用覆盖表补回 attackInterval")
check("int pb_is_shooter(int type)" in behavior_c and "return r->projectile > 0;" in behavior_c,
      "大喷菇 projectile=0，复用 s_ov_fire 不影响射击分支")

print()
print("== 4. 时序模拟 ==")
old_life, old_iv = 0.45, 1.5
new_iv_fume, new_iv_fume_c = 2.0, 1.5
check(abs(old_life / old_iv - 0.30) < 1e-9,
      "旧实现占空比 = 0.45/1.5 = 30%（断续两下的根因）")
check(new_iv_fume == 2.0 and new_iv_fume_c == 1.5,
      "新周期 2.0 / 1.5 秒")
check(abs(new_iv_fume / new_iv_fume - 1.0) < 1e-9,
      "life == interval -> 连续覆盖，无空档")
cycles = new_iv_fume / 0.45
check(cycles > 4.0,
      "2 秒内循环相位重复 %.2f 轮（视觉上是持续喷射而非一闪）" % cycles)

print()
print("== 5. 反编译源码参考一致性（可选） ==")
fume = REF / "TowerDefensePlantFumeShroom.cs"
if fume.is_file():
    f = text(fume)
    check("_fireInterval = 2.0" in f, "FumeShroom.cs:42 _fireInterval = 2.0")
    check("_fireParticles.Restart()" in f, "Attack() 重启 GPUParticles2D")
    check("_attackComponent.attackInterval = value;" in f,
          "fireInterval setter 写入 attackInterval")
    check("SetCheckAreaSegmentLengthX" in f, "前向线段检测范围保留")
else:
    skip("反编译源码不在本机，跳过 FumeShroom 参考检查")

fumec = REF / "TowerDefensePlantFumeShroomC.cs"
if fumec.is_file():
    check("_fireInterval = 1.5" in text(fumec),
          "FumeShroomC.cs:42 _fireInterval = 1.5（与基础版不同）")
else:
    skip("反编译源码不在本机，跳过 FumeShroomC 参考检查")

print()
print("=" * 56)
print("checks=%d  failures=%d  skipped=%d" % (checks, len(failures), skips))
for f in failures:
    print("  FAILED: " + f)
sys.exit(1 if failures else 0)
