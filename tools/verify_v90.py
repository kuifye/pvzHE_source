#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v90 巨人砸扁（Smash）逻辑审计校验。

用法：python3 tools/verify_v90.py
只读，不改文件；逐条打印 PASS/FAIL 并在末尾给总数。
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NATIVE = ROOT / 'native' / 'src'
DECOMP = ROOT / 'PVZ_Hybrid' / 'pvz_src_decompiled' / 'pvz_src'
ORIG_PVZ = ROOT / 'pvz原版、杂交版github代码参考' / 'ports' / 'PVZ-XPLAT-main' / 'src' / 'Lawn'
WORK = ROOT / 'work'

PASS = 0
FAIL = 0


def read(p):
    try:
        return p.read_text(encoding='utf-8-sig')
    except Exception as e:
        print('  !! cannot read %s: %s' % (p, e))
        return ''


def check(cond, msg):
    global PASS, FAIL
    if cond:
        PASS += 1
        print('  PASS  %s' % msg)
    else:
        FAIL += 1
        print('  FAIL  %s' % msg)


def section(title):
    print('\n--- %s ---' % title)


bz = read(NATIVE / 'battle' / 'battle_zombies.c')
pbc = read(NATIVE / 'gameplay' / 'plant_behavior.c')
pbh = read(NATIVE / 'gameplay' / 'plant_behavior.h')
smh = read(NATIVE / 'orig' / 'td_plant_smash.h')
tdz = read(NATIVE / 'orig' / 'td_zombie.h')
tdp = read(NATIVE / 'orig' / 'td_plant.h')
gen = read(ROOT / 'tools' / 'gen_plant_smash.py')
cmakelists = read(ROOT / 'native' / 'CMakeLists.txt')

inst = read(DECOMP / 'TowerDefenseCharacterInstance.cs')
cfg = read(DECOMP / 'TowerDefenseCharacterConfig.cs')
atk = read(DECOMP / 'AttackComponent.cs')
zamb = read(DECOMP / 'TowerDefenseZombieZamboni.cs')
destroy = read(DECOMP / 'DestroyComponent.cs')
char = read(DECOMP / 'TowerDefenseCharacter.cs')
gargbase = read(DECOMP / 'TowerDefenseZombieGargantuarBase.cs')
smashcomp = read(DECOMP / 'GargantuarSmashComponent.cs')
origz = read(ORIG_PVZ / 'Zombie.cpp')
origp = read(ORIG_PVZ / 'Plant.cpp')
plant_full = json.loads(read(WORK / 'plant_full.json') or '{}')

section('1. 反编译源码：SmashHurtApply 的真实规则')
check('double amount = ((character is TowerDefensePlant) ? 100000.0 : num);' in inst,
      '植物被砸时伤害是 100000（与 smashAttack 无关），僵尸才用 num')
check('if (invincibleSmash)' in inst and 'TryExplodeOnSmash()' in inst,
      'invincibleSmash 目标免疫砸击（土豆雷可改为自爆）')
check('return Hurt(amount, playSplatAudio, velocity, hitShield: true, createDamagePart: true, smashHurt);' in inst,
      'Hurt 最后一参 damageLimit = smashHurt')
check('if (damageLimit >= 0.0)' in inst and 'Mathf.Min(num, ApplyDealHurtReduce(damageLimit' in inst,
      'damageLimit 是「单次伤害上限」，不是总血量')
check('public double smashHurt = -1.0;' in cfg,
      'smashHurt 默认 -1（-1=不封顶/必杀）')
check('candidate.instance.smashHurt == 0.0' in atk,
      'smashHurt == 0 的目标被判为砸击免疫（IsSmashImmuneTarget）')
check('private void SmashAttackCellCore(double num, Vector2I grid' in atk and
      'List<TowerDefenseCharacter> characterList = mapCell.characterList;' in atk,
      '一锤砸整格 characterList（AOE，不是单体）')
check('private bool FillOpposingZombiesOnCell' in atk and 'camp != parent.camp' in atk,
      '杂交版把敌对阵营僵尸也纳入砸击（阵营互殴）')
check('public void SmashAttack(int gridRadius = 0)' in smashcomp and
      'towerDefenseZombieConfig.smashAttack * _runtimeDamageMultiplier' in smashcomp,
      'Smash clip 事件帧触发，伤害源是 config.smashAttack')
check('if (!CanTarget(candidate) || !CanCollision(candidate.instance.maskFlags))' in gargbase,
      '巨人索敌用 CanCollision(自己的 collisionFlags)')
check('return (maskFlags & instance.collisionFlags) != 0;' in char,
      'CanCollision = 目标 maskFlags & 攻击者 collisionFlags')

section('2. 反编译源码：砸死仍触发亡语 / 冰车碾地刺')
check('if (character.isSmash)' in destroy and
      'SpecialDestroyAsync(SpecialDestroyType.Smash' in destroy,
      '砸死的角色走 SpecialDestroyType.Smash（压扁演出）')
# v91 更正：isSmash 只换表现，亡语照跑。
#   DestroyAsync() 里 NotifyOwnerBeforeDestroy()（亡语爆炸）与
#   ExecuteDeathEvents()（dieEvent）都排在 isSmash 分支**之前**；
#   SpecialDestroyAsync() 内部又会调 ApplyDestroySetAsync() -> DestroySet()。
pos_notify = destroy.find('NotifyOwnerBeforeDestroy(character);')
pos_die_ev = destroy.find('ExecuteDeathEvents(character);')
pos_smash = destroy.find('if (character.isSmash)')
check(0 <= pos_notify < pos_smash and 0 <= pos_die_ev < pos_smash,
      '亡语爆炸与 dieEvent 都排在 isSmash 分支之前 -> 砸死照样触发')
spec_start = destroy.find('private async Task SpecialDestroyAsync(')
check(spec_start > 0 and
      'ApplyDestroySetAsync(tree, version)' in destroy[spec_start:],
      'SpecialDestroyAsync 内部仍调 ApplyDestroySetAsync -> DestroySet 照跑')
check('double spikeHurt = attackComponent.target.instance.spikeHurt;' in zamb and
      'target.Hurt(100000.0' in zamb and 'Die();' in zamb,
      '冰车碾地刺：spikeHurt 作 damageLimit，随后自己 Die()')
check('void Zombie::SquishAllInSquare' in origz and 'mBoard->IteratePlants(aPlant)' in origz,
      '原版 SquishAllInSquare 只遍历 plants（原版只砸植物）')
check('void Plant::Squish()' in origp and 'mSquished = true;' in origp,
      '原版 Plant::Squish 压成饼，不走常规死亡')

section('3. pck 数值：smashHurt / HP 与应挨几下')
expect_smash = {
    'PlantIceStinky': 100.0,
    'PlantSpikeRock': 50.0,
    'PlantTallnutPS': 1000.0,
    'PlantIceTallnut': 1000.0,
    'PlantSpikeChomper': 500.0,
    'PlantSpikeShroom': 1000.0,
    'PlantGarlicTallnut': 2667.0,
    'PlantPrimalNut': 1000.0,
    'PlantRobot': 1000.0,
}
actual_smash = {n: v.get('smashHurt') for n, v in plant_full.items()
                if isinstance(v, dict) and v.get('smashHurt') not in (None, -1.0, -1)}
check(actual_smash == expect_smash,
      'pck 里正好 9 株植物带非默认 smashHurt，数值全部吻合')
check(plant_full['PlantSpikeRock']['hitpoints'] == 450.0 and
      plant_full['PlantSpikeRock']['smashHurt'] == 50.0,
      '地刺王 HP450 / 每次 50 -> 需要 9 下才死')
check(plant_full['PlantIceTallnut']['hitpoints'] == 8000.0 and
      plant_full['PlantIceTallnut']['smashHurt'] == 1000.0,
      '高冰果 HP8000 / 每次 1000 -> 需要 8 下才死')
check(plant_full['PlantGarlicTallnut']['smashHurt'] == 2667.0 and
      plant_full['PlantGarlicTallnut']['hitpoints'] == 8000.0,
      '大蒜高坚果 2667/次 -> 3 下才死')
check(plant_full['PlantWallnut'].get('smashHurt', -1.0) in (None, -1.0, -1) and
      plant_full['PlantWallnut']['hitpoints'] == 4000.0,
      '普通坚果墙没有 smashHurt -> 应 1 下必杀（旧实现要 3 下）')
rows = re.findall(r'\{\s*"([A-Za-z0-9_]+)",\s*(-?[\d.]+)f,\s*(-?[\d.]+)f\s*\}', smh)
rowmap = {n: (float(a), float(b)) for n, a, b in rows}
check(rowmap.get('PlantSpikeRock') == (50.0, 50.0),
      '生成表含地刺王 smashHurt=50 / spikeHurt=50')
check(rowmap.get('PlantIceTallnut') == (1000.0, 1000.0),
      '生成表含高冰果 smashHurt=1000 / spikeHurt=1000')
check(len(rows) == len([1 for n, v in plant_full.items()
                        if isinstance(v, dict) and
                        (v.get('smashHurt', -1.0) not in (None, -1.0, -1) or
                         v.get('spikeHurt', -1.0) not in (None, -1.0, -1))]),
      '生成表行数 = JSON 中任一字段非默认值的植物数')
bad = []
for name, smash, spike in rows:
    v = plant_full.get(name)
    if not v or abs(float(smash) - float(v.get('smashHurt', -1.0) if v.get('smashHurt') is not None else -1.0)) > 0.01 \
       or abs(float(spike) - float(v.get('spikeHurt', -1.0) if v.get('spikeHurt') is not None else -1.0)) > 0.01:
        bad.append(name)
check(not bad, '生成表逐行与 plant_full.json 一致（%d 行）' % len(rows))
check('tools/gen_plant_smash.py' in smh and 'work/plant_full.json' in gen,
      '数据表由生成器产出，标注来源可复现')

section('4. native：查表 API')
for api in ('int pb_can_be_targeted(int type, int attacker_coll);',
            'float pb_smash_hurt(int type);', 'float pb_spike_hurt(int type);'):
    check(api in pbh, '头文件声明 %s' % api.split('(')[0].split()[-1])
check('return pb_can_be_targeted(type, TD_ZCOLL_NORMAL);' in pbc,
      'pb_can_be_eaten 复用通用 coll 判定')
check('return (attacker_coll & r->maskFlags) != 0;' in pbc,
      'pb_can_be_targeted 按攻击者 coll 位与（CanCollision）')
check('td_plant_smash_hurt(r->saveName)' in pbc and 'td_plant_spike_hurt(r->saveName)' in pbc,
      '按植物名查 smashHurt / spikeHurt')
check('#include "orig/td_plant_smash.h"' in pbc, 'plant_behavior.c 引入生成表')

section('5. native：巨人能锁定地刺王、能砸多下')
check('static int plant_is_zombie_target_for(const Zombie *z, int type)' in bz and
      '(zdef(z)->smash > 0.0f) ? zdef(z)->coll : TD_ZCOLL_NORMAL' in bz,
      '新增按攻击者 coll 的索敌判定')
check(bz.count('plant_is_zombie_target_for(z, q->type)') >= 3,
      '目标检索 / 两格植物 / 砸击结算都改用新判定')
check('"ZombieGargantuar",             3000.0f' in tdz and re.search(
      r'"ZombieGargantuar",\s*3000\.0f,\s*0\.0f,\s*100\.0f,\s*12\.0f,\s*41,\s*9', tdz) is not None,
      '巨人 collisionFlags=41（含 GRIDITEM 8），能命中 mask=8 的地刺')
check('"PlantSpikeRock"' in tdp and re.search(r'"PlantSpikeRock".*?\b8,\s*9,', tdp, re.S) is not None,
      '地刺王确实在主数据表里且 maskFlags=8')
check('float limit = pb_smash_hurt(q->type);' in bz and 'if (limit == 0.0f) continue;' in bz,
      '砸击按植物 smashHurt 结算，0 = 免砸')
check('pdmg = 100000.0f;' in bz and 'pdmg = limit * (float)hits;' in bz,
      '默认一锤必杀；有上限的植物按次数扣血')
check('static int zombie_smash_hit_count(const Zombie *z, float hurt)' in bz,
      '掉帧跨多个 smash 事件帧时按 hits 逐次结算')
check('zombie_hurt_plant_ex(ctx, z, q, col, pdmg, 1);' in bz,
      '植物砸击走 is_smash=1 专用伤害路径（只换表现）')
check('if (!is_smash) {' not in bz and '(void)is_smash;' in bz,
      '死亡钩子不再被 is_smash 拦截（v91 更正）')
check('if (pb_death_explode(target->type, &dx))' in bz and
      'battle_plants_death_spawn(ctx->world,ctx->effects->plants,target, z->row, col);' in bz,
      '砸死植物仍触发亡语爆炸 + DestroySet（僵尸坚果出巨人）')
check('zombie_squash_push(w, 1, ptype, cx, z->row, S(70.0f), 0);' in bz,
      '被砸死的植物仍生成压扁残影')
check('if (!was_dying && t->dying) t->squashed = 1;' in bz,
      '被砸死的敌对阵营僵尸仍压扁（杂交版阵营互殴）')

section('6. native：车类 10000 误用 / 冰车碾地刺')
check('return (d && d->smash > 0.0f) ? d->smash : 0.0f;' in bz and
      '10000.0f' not in bz.split('static inline float zombie_smash_damage')[1].split('}')[0],
      'zombie_smash_damage 返回 config.smashAttack 原值，不再全局 10000')
check('ResolveVehicleSmashDamage' in bz and
      'ctx->effects->plants->damage_zombie(t, hurt);' in bz,
      '车类 10000 只用于砸植物分支；砸敌对僵尸仍用原始 hurt')
check('if (!td_zombie_is_vehicle(zdef(z))) return;' in bz,
      'zombie_update_crush 收窄为冰车专用（巨人不再被静默删地刺）')
check('float limit = pb_spike_hurt(sp->type);' in bz and
      'sp->hp -= dmg;' in bz and 'sp->hp = 0.0f;' not in bz.split('static void zombie_update_crush')[1].split('static int zombie_try_pole')[0],
      '冰车碾地刺按 spikeHurt 扣血，不再无条件清零')
check('z->hp = 0.0f;' in bz and 'ctx->effects->start_death(z);' in bz,
      '冰车撞地刺仍同归于尽')
check('"ZombieZamboni",                1080.0f' in tdz,
      '冰车在数据表中（physique=VEHICLE）')

section('7. 数值模拟：按新规则应挨几下')
def hits_to_die(name):
    v = plant_full[name]
    hp = float(v['hitpoints'])
    limit = float(v.get('smashHurt', -1.0) or -1.0)
    if limit < 0:
        return 1
    if limit == 0:
        return None
    n = 0
    while hp > 0:
        hp -= limit
        n += 1
    return n

check(hits_to_die('PlantSpikeRock') == 9, '地刺王 9 下才死')
check(hits_to_die('PlantIceTallnut') == 8, '高冰果 8 下才死')
check(hits_to_die('PlantGarlicTallnut') == 3, '大蒜高坚果 3 下才死')
check(hits_to_die('PlantWallnut') == 1, '普通坚果墙 1 下必杀')
check(hits_to_die('PlantTallnutPS') == 8 and hits_to_die('PlantSpikeShroom') == 4,
      '其余带 smashHurt 的植物按 HP/limit 收敛到整数次')

section('8. 边界：无新增源文件 / 贴图 / CMake 改动')
check('gen_plant_smash.py' in gen, '生成器存在')
check('td_plant_smash.h' in smh or 'TD_PLANT_SMASH_H' in smh, '生成表存在')
check(not (NATIVE / 'battle' / 'smash_logic.c').exists(), '没有新增 .c（纯头文件查表）')
check('td_plant_smash.h' not in cmakelists, 'CMakeLists 无需登记头文件')
check('verify_v90.py' not in cmakelists, '校验脚本不进构建')

print('\n==== v90 smash audit: %d PASS / %d FAIL ====' % (PASS, FAIL))
sys.exit(1 if FAIL else 0)
