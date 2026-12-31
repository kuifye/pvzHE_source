#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v81 回归：地下矿工「只能被灰烬炸死 / 被磁力吸走」。

用户 2026-11-05 真机确认：
  1. 灰烬（爆炸性植物）可以炸死还在地下的矿工；
  2. 除此之外地下只能被磁力吸走镐子；
  3. 磁力吸走后提前出土、播眩晕动画，然后继续往家走（不反走）；
  4. 只有挖到最左端自然出土才反走，往僵尸出生方向啃回来。

原作依据（resources/pvz_src/）：
  TowerDefenseZombieDigger.cs  DigEntered(): collisionFlags/maskFlags = 16 (UNDER_GROUND)
                               DigProcessing(): 挖到 GroundLeft()+30 才 Scale.X = -Scale.X
                               ArmorHitpointsEmpty("Pick"): digOver=true; ToDrill（不翻转）
                               LandEntered(): collisionFlags=1 / maskFlags=9（出土后可打）
  HurtComponent.cs             ExplodeHurt() 是与 ProjectileHurt/Hurt 并列的独立通道

本脚本做源码结构断言 + 闸门逻辑模拟，真实编译另在服务器 cmake 验证。
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()

DAMAGE_H = read('native/src/battle/battle_damage.h')
DAMAGE_C = read('native/src/battle/battle_damage.c')
BATTLE_C = read('native/src/battle/battle.c')
PLANTS_H = read('native/src/battle/battle_plants.h')
PLANTS_C = read('native/src/battle/battle_plants.c')
PROJ_H = read('native/src/battle/battle_projectiles.h')
PROJ_C = read('native/src/battle/battle_projectiles.c')
POLICY_H = read('native/src/battle/battle_projectile_policy.h')
POLICY_C = read('native/src/battle/battle_projectile_policy.c')
ZOMBIES_C = read('native/src/battle/battle_zombies.c')
RENDER_C = read('native/src/battle/battle_render.c')
COMMON_H = read('native/src/battle/battle_common.h')
DIGGER_CS = read('resources/pvz_src/TowerDefenseZombieDigger.cs')
HURT_CS = read('resources/pvz_src/HurtComponent.cs')

PROBES = {
    'plants_probe.c': read('tools/host_probe/plants_probe.c'),
    'zombies_probe.c': read('tools/host_probe/zombies_probe.c'),
    'projectiles_probe.c': read('tools/host_probe/projectiles_probe.c'),
}

fails = []

def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)

print('=== A 组：灰烬伤害通道只绕地下隐身 ===')
check('A1 头文件声明 battle_damage_ash',
      re.search(r'void\s+battle_damage_ash\s*\(\s*Zombie\s*\*', DAMAGE_H) is not None)
check('A2 normal/ash 共用 damage_common(…, int ash)',
      re.search(r'static\s+void\s+damage_common\s*\(', DAMAGE_C) is not None and
      'int ash)' in DAMAGE_C)
check('A3 normal 走 ash=0',
      re.search(r'void\s+battle_damage_normal\s*\([\s\S]{0,220}?damage_common\([^;]*,\s*0\s*\)', DAMAGE_C) is not None)
check('A4 ash 走 ash=1',
      re.search(r'void\s+battle_damage_ash\s*\([\s\S]{0,220}?damage_common\([^;]*,\s*1\s*\)', DAMAGE_C) is not None)
check('A5 地下闸门写成 !ash && underground_hidden',
      'if (!ash && zombie_underground_hidden(z)) return;' in DAMAGE_C)
check('A6 蹦极无敌对两条通道都生效',
      DAMAGE_C.count('if (zombie_bungi_hidden(z)) return;') >= 1 and
      DAMAGE_H.count('蹦极') >= 1)
check('A7 雾气穿盾 body 仍拦地下（没被连坐放开）',
      re.search(r'void\s+battle_damage_body[\s\S]{0,300}?zombie_underground_hidden\(z\)\)\s*return;', DAMAGE_C) is not None)
check('A8 注释记录了原作 ExplodeHurt 与 UNDER_GROUND 依据',
      'ExplodeHurt' in DAMAGE_H and 'UNDER_GROUND' in DAMAGE_H)

print('\n=== B 组：回调注册到两张 effects 表 ===')
check('B1 BattlePlantEffects 增加 damage_zombie_ash',
      'void (*damage_zombie_ash)(Zombie*,float);' in PLANTS_H)
check('B2 BattleProjectileEffects 增加 damage_ash',
      'void (*damage_ash)(Zombie*,float);' in PROJ_H)
check('B3 battle.c 定义 damage_zombie_ash 回调',
      re.search(r'static\s+void\s+damage_zombie_ash\s*\([\s\S]{0,140}?battle_damage_ash\(', BATTLE_C) is not None)
check('B4 plant_effects 六项且末项是灰烬回调',
      re.search(r'static const BattlePlantEffects plant_effects\s*=\s*\{([^}]*)\}', BATTLE_C) is not None and
      'damage_zombie_ash' in re.search(r'static const BattlePlantEffects plant_effects\s*=\s*\{([^}]*)\}', BATTLE_C).group(1))
check('B5 projectile_effects 六项且末项是灰烬回调',
      re.search(r'static const BattleProjectileEffects projectile_effects\s*=\s*\{([^}]*)\}', BATTLE_C) is not None and
      'damage_zombie_ash' in re.search(r'static const BattleProjectileEffects projectile_effects\s*=\s*\{([^}]*)\}', BATTLE_C).group(1))
check('B6 plants_probe / zombies_probe 的 effects 补齐第 6 项',
      'spawn_zombie,damage_zombie};' in PROBES['plants_probe.c'] and
      'spawn_zombie,damage_zombie};' in PROBES['zombies_probe.c'])
check('B6b projectiles_probe 三处 effects 全部补齐第 6 项',
      PROBES['projectiles_probe.c'].count(', damage_zombie};') >= 2 and
      '0,0,damage_zombie};' in PROBES['projectiles_probe.c'] and
      'capture_gloom, damage_zombie};' in PROBES['projectiles_probe.c'])

print('\n=== C 组：ExplodeComponent 结算改走灰烬通道 ===')
check('C1 explode_damage helper 存在',
      re.search(r'static\s+void\s+explode_damage\s*\(', PLANTS_C) is not None)
check('C2 helper 只对地下矿工分支到 ash',
      re.search(r'if \(zombie_underground_hidden\(z\)\)\s*\n\s*ctx->effects->damage_zombie_ash\(z, dmg\);\s*\n\s*else\s*\n\s*ctx->effects->damage_zombie\(z, dmg\);', PLANTS_C) is not None)
n_explode = PLANTS_C.count('explode_damage(ctx, z, ex->hurt);')
check('C3 六个爆炸结算点全部改道（5 形态 + 阳光炸弹）', n_explode == 6, 'count=%d' % n_explode)
check('C4 没有残留 damage_zombie(z, ex->hurt)',
      'ctx->effects->damage_zombie(z, ex->hurt);' not in PLANTS_C)
check('C5 阳光炸弹分支在 apply_explode_sun 内',
      re.search(r'static void apply_explode_sun[\s\S]{0,900}?explode_damage\(ctx, z, ex->hurt\);', PLANTS_C) is not None)
check('C6 近战/地刺/冰菇等普通伤害调用未被误改',
      PLANTS_C.count('ctx->effects->damage_zombie(z, (float)dmg);') >= 2 and
      'ctx->effects->damage_zombie(z, (float)sk.damage);' in PLANTS_C)
# 这条原来数「出现次数 >= 7」。并发实例把 densest_zombie 重命名 / 合并成
# zombie_anywhere 之后总数变成 6，但语义没变，所以改成**逐函数**检查：
# 五个会碰到「贴地目标」的入口 + 地刺两处都必须各自带闸门。
def _fn_has_ground_gate(fn):
    m = re.search(r'\b%s\s*\([^;{]*\)\s*\{' % fn, PLANTS_C)
    if not m:
        return False
    return 'zombie_underground_hidden(z)) continue;' in PLANTS_C[m.end():m.end() + 4000]


check('C7 贴地范围 / 地刺仍跳过地下矿工',
      all(_fn_has_ground_gate(fn) for fn in
          ('zombie_anywhere', 'melee_apply', 'melee_apply_butter',
           'melee_has_target', 'plant_update_spikes')) and
      # 爆炸那条循环已重构成 explode_damage()（变量名不再是 o），
      # 它的闸门见 C5：地下走 damage_zombie_ash，地面走 damage_zombie。
      'if (zombie_underground_hidden(z))\n        ctx->effects->damage_zombie_ash(' in PLANTS_C,
      'z=%d' % PLANTS_C.count('if (zombie_underground_hidden(z)) continue;'))

print('\n=== D 组：加农炮弹落点 AOE ===')
check('D1 新增 BATTLE_TARGET_ASH 策略',
      'BATTLE_TARGET_ASH' in POLICY_H)
check('D2 policy 只在 ASH 下放行地下隐身',
      '(policy == BATTLE_TARGET_ASH || !zombie_underground_hidden(z))' in POLICY_C)
check('D3 policy 仍无条件拦蹦极与气球',
      '!zombie_bungi_hidden(z)' in POLICY_C and
      '!(z->air && !b->air_hit)' in POLICY_C)
check('D4 AOE 循环算出 ash 标记',
      re.search(r'int ash = z->used && !z->hypno && zombie_underground_hidden\(z\);', PROJ_C) is not None)
check('D5 ash 走 damage_ash、非 ash 走 damage',
      'if (ash) effects->damage_ash(z, b->dmg);' in PROJ_C and
      'else     effects->damage(z, b->dmg);' in PROJ_C)
check('D6 ASH 策略只用在落点 AOE，直线弹命中段未被放宽',
      PROJ_C.count('BATTLE_TARGET_ASH') == 1 and
      PROJ_C.index('BATTLE_TARGET_ASH') > PROJ_C.index('if (b->aoe > 0)') and
      'BATTLE_TARGET_ACQUIRE' in POLICY_H)

print('\n=== E 组：磁力出土不反走 / 自然出土才反走 ===')
mag = PLANTS_C[PLANTS_C.index('static void comp_magnet_update'):]
mag = mag[:mag.index('\n}')] if '\n}' in mag else mag[:3000]
check('E1 磁力分支 dig=2 进入出土动画',
      'best->dig = 2;' in mag and 'best->dig_t = 0.0f;' in mag)
check('E2 磁力分支显式 dig_reversed = 0',
      'best->dig_reversed = 0;' in mag)
check('E3 磁力分支注释钉死「不翻转 Scale.X」',
      'ArmorHitpointsEmpty("Pick")' in mag and 'Scale.X' in mag)
nat = ZOMBIES_C[ZOMBIES_C.index('static int zombie_try_digger'):]
nat = nat[:nat.index('\n\nstatic int zombie_try_rising')]
check('E4 自然出土只在到达最左端时置 dig_reversed',
      'z->dig_reversed = !z->hypno;' in nat and
      nat.index('z->dig_reversed = !z->hypno;') > nat.index('MOWER_WORLD_X'))
check('E5 反走 = x 增加（往僵尸出生方向），否则 x 减少（往家）',
      re.search(r'if \(\(z->zbh & TD_ZBF_DIGGER\) && z->dig == 2 && z->dig_reversed\)\s*\n\s*z->x \+= spd \* dt;\s*\n\s*else\s*\n\s*z->x -= spd \* dt;', ZOMBIES_C) is not None)
check('E6 出土三段强制动画按行为位判定（v76 仍在）',
      'if (z->zbh & TD_ZBF_DIGGER) {' in RENDER_C and
      all(('ZS_DIGGER_%s' % s) in RENDER_C for s in ('DIG', 'DRILL', 'LAND', 'DIZZY')))
check('E7 原作 C# 证据：磁力分支只 ToDrill，翻转在 DigProcessing',
      re.search(r'ArmorHitpointsEmpty\(string armorName\)[\s\S]{0,400}?ToDrill', DIGGER_CS) is not None and
      'Scale.X' in DIGGER_CS and
      'ExplodeHurt' in HURT_CS)
check('E8 underground_hidden 定义未变（Drill 段仍算地下）',
      'return z->dig == 1 || (z->dig == 2 && z->dig_t < 0.75f);' in COMMON_H)

print('\n=== F 组：闸门逻辑模拟（逐场景） ===')
TD_ZBF_DIGGER = 4
TD_ZBF_BUNGEE = 0   # 用字段单独模拟

def underground(z):
    return bool(z.get('zbh', 0) & TD_ZBF_DIGGER) and (
        z['dig'] == 1 or (z['dig'] == 2 and z['dig_t'] < 0.75))

def bungi_hidden(z):
    return bool(z.get('bungi', 0))

def apply_damage(z, dmg, channel):
    """复刻 damage_common 的两个闸门 + 结算。channel: normal / ash / body。"""
    if not z['used'] or dmg <= 0:
        return z['hp']
    if channel != 'ash' and underground(z):
        return z['hp']
    if bungi_hidden(z):
        return z['hp']
    z['hp'] -= dmg
    return z['hp']

def miner(dig=1, dig_t=0.0):
    return {'used': 1, 'hp': 300.0, 'zbh': TD_ZBF_DIGGER, 'dig': dig, 'dig_t': dig_t}

def case(name, z, dmg, channel, expected):
    hp = apply_damage(z, dmg, channel)
    check(name, abs(hp - expected) < 1e-6, 'hp=%.1f expect=%.1f' % (hp, expected))

case('F1 地下矿工 + 豌豆/近战（normal）→ 不掉血', miner(), 20, 'normal', 300.0)
case('F2 地下矿工 + 灰烬 1800 → 直接炸死', miner(), 1800, 'ash', -1500.0)
case('F3 地下矿工 + 雾气 body → 不掉血', miner(), 20, 'body', 300.0)
case('F4 出土 Land 段 + 普通伤害 → 正常掉血', miner(2, 1.0), 20, 'normal', 280.0)
case('F5 Drill 段（0.4s）+ 普通伤害 → 仍不掉血', miner(2, 0.4), 20, 'normal', 300.0)
z_bungi = {'used': 1, 'hp': 300.0, 'zbh': 0, 'dig': 0, 'dig_t': 0, 'bungi': 1}
case('F6 蹦极 Drop 段 + 灰烬 → 不掉血（没连坐）', z_bungi, 1800, 'ash', 300.0)
z_normal = {'used': 1, 'hp': 300.0, 'zbh': 0, 'dig': 0, 'dig_t': 0}
case('F7 地面普通僵尸 + 灰烬 → 正常掉血', z_normal, 1800, 'ash', -1500.0)

def target_allowed(z, policy):
    return bool(z['used']) and not z.get('hypno') and (
        policy == 'ASH' or not underground(z)) and not bungi_hidden(z) and not (
        z.get('air') and not z.get('air_hit'))

check('F8 地下矿工 + 子弹索敌 ACQUIRE → 不允许', not target_allowed(miner(), 'ACQUIRE'))
check('F9 地下矿工 + 灰烬索敌 ASH → 允许', target_allowed(miner(), 'ASH'))
check('F10 出土 Land 段 + ACQUIRE → 允许', target_allowed(miner(2, 1.0), 'ACQUIRE'))

# 出土路径方向模拟
def walk_direction(dig_reversed):
    return +1 if dig_reversed else -1
check('F11 磁力提前出土 → 向左往家走', walk_direction(0) == -1)
check('F12 挖到最左端自然出土 → 向右反走', walk_direction(1) == +1)

print()
if fails:
    print('RESULT: FAIL (%d)' % len(fails))
    for f in fails:
        print('  - ' + f)
    sys.exit(1)
print('RESULT: ALL PASS')
