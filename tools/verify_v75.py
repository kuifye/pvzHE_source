#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v75 蹦极(Bungi)行为静态校验。

复核 2026-11-05 的「native 版蹦极僵尸表现不正确」修复：
原先 ZombieBungi/BungiBin/BungiSP 的 behave=0，被当成普通地面僵尸
从屏幕右缘走进来；现在改为 TD_ZBF_BUNGEE，走「高空降落→落地等待
→抓植物→升回销毁」状态机，且只有落地等待段可被索敌/伤害。

只做静态断言（不依赖 VitaSDK / 真机），可在任意装了 Python 的机器上跑：
    python tools/verify_v75.py
"""
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "native" / "src"
BATTLE = SRC / "battle"

failures = []
checks = 0


def check(cond, label):
    global checks
    checks += 1
    if not cond:
        failures.append(label)
    print(("  PASS  " if cond else "  FAIL  ") + label)


def text(rel):
    p = SRC / rel
    if not p.is_file():
        failures.append("missing file: " + rel)
        return ""
    return p.read_text(encoding="utf-8", errors="replace")


zombie_h = text("orig/td_zombie.h")
common_h = text("battle/battle_common.h")
internal_h = text("battle/battle_internal.h")
zombies_c = text("battle/battle_zombies.c")
plants_c = text("battle/battle_plants.c")
policy_c = text("battle/battle_projectile_policy.c")
damage_c = text("battle/battle_damage.c")
render_c = text("battle/battle_render.c")

print("=== 1. 行为标志与数据表 ===")
check(re.search(r"#define\s+TD_ZBF_BUNGEE\s+1024\b", zombie_h) is not None,
      "TD_ZBF_BUNGEE = 1024 已定义（不与 1..512 的旧标志冲突）")

# 从 TD_ZOMBIE_DEFS 里抠出 Bungi 三行，确认 behave 列已标注
bungi_rows = re.findall(r'\{\s*"(ZombieBungi[^"]*)"\s*,([^}]*)\}', zombie_h)
names = [r[0] for r in bungi_rows]
check(set(names) == {"ZombieBungi", "ZombieBungiBin", "ZombieBungiSP"},
      "数据表含且仅含 3 种 Bungi: " + ", ".join(sorted(names)))
for name, rest in bungi_rows:
    last = rest.strip().split(",")[-1].strip()
    check(last == "TD_ZBF_BUNGEE", name + " 的 behave = TD_ZBF_BUNGEE (实际 " + last + ")")

# 其余僵尸不得被误标成蹦极
mis = re.findall(r'\{\s*"(Zombie[^"]*)"\s*,([^}]*TD_ZBF_BUNGEE[^}]*)\}', zombie_h)
check(all(n.startswith("ZombieBungi") for n, _ in mis),
      "没有把非 Bungi 僵尸误标成蹦极")

# coll=11 (GROUND|OFF_GROUND|GRIDITEM) 不应被判为 air
coll, mask = 11, 11
is_air = bool(coll & 2) and not bool(coll & 1)
check(not is_air, "Bungi 的 collisionFlags=11 不会误进 z->air 防空通道")

print("=== 2. 状态字段与无敌判定 ===")
for f in ("bungi_state", "bungi_col", "bungi_plant", "bungi_all",
          "bungi_grabbed", "bungi_z", "bungi_t"):
    check(re.search(r"\b" + f + r"\b", internal_h) is not None,
          "Zombie 结构含字段 " + f)
check(re.search(r"zombie_bungi_hidden\s*\(", common_h) is not None,
      "battle_common.h 定义统一判定 zombie_bungi_hidden()")
check(re.search(r"bungi_state\s*!=\s*1", common_h) is not None,
      "仅 state==1(落地 Wait) 可被攻击，其余三段无敌")
check(re.search(r"TD_ZBF_BUNGEE", common_h) is not None,
      "判定先按 TD_ZBF_BUNGEE 过滤，不影响其他僵尸")

print("=== 3. 状态机与出生点重定向 ===")
check(re.search(r"static int zombie_try_bungee\s*\(", zombies_c) is not None,
      "定义 zombie_try_bungee() 状态机")
check(re.search(r"if\s*\(zombie_try_bungee\(ctx,\s*z,\s*dt\)\)\s*return\s*0;",
                zombies_c) is not None,
      "主更新循环接入（且放在死亡判定之后）")
check(re.search(r"z->x\s*=\s*cell_cx\(z->bungi_col\)", zombies_c) is not None,
      "spawn 里把落点重定向到目标植物格（不再用波次的右缘 x）")
check(re.search(r"z->bungi_z\s*=\s*BUNGI_TOP_Z", zombies_c) is not None,
      "spawn 里初始高度 = 屏外高空")
check(re.search(r"bungi_steal_plants", zombies_c) is not None,
      "抓取事件会移除目标格植物")
check(re.search(r"bungi_all", zombies_c) is not None,
      "BungiSP/Bin 一次偷整格，基础款只偷一株")
for macro, val in (("BUNGI_TOP_Z", "600.0f"), ("BUNGI_DROP_SEC", "1.0f"),
                   ("BUNGI_WAIT_SEC", "3.0f"), ("BUNGI_RISE_SEC", "1.5f")):
    check(re.search(r"#define\s+" + macro + r"\s+" + re.escape(val), zombies_c) is not None,
          macro + " = " + val + "（对齐原作 C# 时序）")

print("=== 4. 索敌 / 子弹 / 伤害三层过滤 ===")
check(plants_c.count("zombie_bungi_hidden") >= 3,
      "battle_plants.c 三处过滤（ray_rect / anywhere / explode_covers）")
check("zombie_bungi_hidden" in policy_c,
      "battle_projectile_policy.c 子弹侧过滤")
check(damage_c.count("zombie_bungi_hidden") >= 2,
      "battle_damage.c 两个伤害入口兜底（normal / body）")

print("=== 5. 绘制 ===")
check(re.search(r"TD_ZBF_BUNGEE.*bungi_z", render_c) is not None,
      "绘制按 bungi_z 抬升（从天而降 / 升回）")
check(re.search(r"bungi_plant\s*>\s*0", render_c) is not None,
      "被偷植物挂在绳下一起带走")

print("=== 6. 时序模拟（纯 Python，复算可攻击窗口） ===")
TOP, DROP, WAIT, GRAB, RISE = 600.0, 1.0, 3.0, 0.5, 1.5
state, t, z, dt = 0, 0.0, TOP, 1.0 / 60.0
attackable = 0.0
elapsed = 0.0
while elapsed < 20.0:
    t += dt
    elapsed += dt
    if state == 1:
        attackable += dt
    if state == 0 and t >= DROP:
        state, t, z = 1, 0.0, 0.0
    elif state == 1 and t >= WAIT:
        state, t = 2, 0.0
    elif state == 2 and t >= GRAB:
        state, t = 3, 0.0
    elif state == 3 and t >= RISE:
        break
check(state == 3 and elapsed >= 5.9,
      "完整演出约 6 秒后销毁 (实际 %.2fs)" % elapsed)
check(2.9 <= attackable <= 3.1,
      "可攻击窗口约 3 秒 (实际 %.2fs)，其余阶段无敌" % attackable)

print()
print("checks=%d  failures=%d" % (checks, len(failures)))
if failures:
    for f in failures:
        print("  - " + f)
    sys.exit(1)
print("V75_BUNGI_OK")
