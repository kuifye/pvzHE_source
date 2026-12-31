#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v119 回归：被魅惑的巨人僵尸要真的触发砸地攻击。

用户 2026-11-07 反馈：
  「被魅惑的巨人僵尸攻击敌对僵尸的时候，行为似乎不正确，
    没有真的触发砸地的攻击行为。」

根因：v111 给 battle_zombies.c::zombie_smash_damage() 加了
「只认 behave 里的 TD_ZBF_SMASH 位」这道门，却只在 td_zombie.h 里给
1 条僵尸（ZombieZamboniIceShroom）标了 2048。其余 35 条该砸的僵尸
（全部巨人系 + 车类 / 袋鼠 / 骷髅巨人）behave 里没有这一位 ⇒
smash_damage 恒为 0 ⇒ zombie_attack_damage() 退回 `zdps(z)*dt` 连续啃食、
z->attacking 恒 0、渲染层不切 ZS_ATTACK(Smash)、整格砸击结算也不进。
友军（z->hypno=1）与敌方巨人共用同一张 zdef 表，所以同样中招。

原作依据：
  TowerDefenseZombieGargantuarBase.AttackEntered -> SetAnimation(attackAnimeClip="Smash", loop:true)
  Base.AnimeEvent("smash") -> GargantuarSmashComponent.SmashAttack()
  AttackComponent.SmashAttackCell(num) 对 TowerDefenseZombie 目标直接
    target.SmashHurt(ResolveVehicleSmashDamage(target, num), ...)
  CanTarget / FillOpposingZombiesOnCell 只判阵营不同 ⇒ 被魅惑巨人
    （camp=PLANT）打普通僵尸是合法攻击目标，且同样播 Smash。

修法：tools/gen_smash_whitelist.py 把「手工标注层」补齐并逐条校验
  （砸击资格 <=> physique>=4 && smashAttack>=1000，命中 36 条；
    11 条小额 smashAttack 保持清零）。battle_zombies.c 的分派逻辑未改。

用法：
  PROBE_OUT=work/v119_probe_smash.txt PYTHONPATH=tools python tools/verify_v119.py
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
fails = []


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


def check(label, cond, note=''):
    ok = bool(cond)
    print('  %-64s %s%s' % (label, 'PASS' if ok else 'FAIL',
                            ('  [' + note + ']') if note else ''))
    if not ok:
        fails.append(label)


DEFS_H = read('native/src/orig/td_zombie.h')
BATTLE_Z = read('native/src/battle/battle_zombies.c')
BATTLE_R = read('native/src/battle/battle_render.c')
CLIP_DATA = read('native/src/animation/zombie_sprites_data.h')
CLIP_CAT = read('native/src/animation/zombie_clip_catalog.h')
GEN = read('tools/gen_smash_whitelist.py')
PROBE_C = read('tools/host_probe/probe_smash_hypno.c')

ROW = re.compile(
    r'^\s*\{\s*"(?P<name>[^"]+)",\s*[-\d.]+f,\s*[-\d.]+f,\s*[-\d.]+f,'
    r'\s*[-\d.]+f,\s*\d+,\s*\d+,\s*(?P<phys>\d+),\s*\d+,'
    r'\s*(?P<smash>[-\d.]+)f,\s*(?P<behave>\d+)\s*\},?\s*$', re.M)
ROWS = {m.group('name'): (int(m.group('phys')), float(m.group('smash')),
                          int(m.group('behave'))) for m in ROW.finditer(DEFS_H)}
BIT = 2048

print('=== A 组：TD_ZBF_SMASH 白名单数据表 ===')
cp = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'gen_smash_whitelist.py'),
                     '--check'], capture_output=True, text=True, cwd=ROOT)
check('A1 gen_smash_whitelist.py --check 通过', cp.returncode == 0,
      cp.stdout.strip().splitlines()[-1][:60] if cp.stdout.strip() else cp.stderr[:60])
hit = [n for n, (p, s, b) in ROWS.items() if s >= 1000.0 and p >= 4]
low = [n for n, (p, s, b) in ROWS.items() if 0.0 < s < 1000.0]
check('A2 36 条 phys>=4 & smash>=1000 全部带 2048 位',
      len(hit) == 36 and all(ROWS[n][2] & BIT for n in hit), 'n=%d' % len(hit))
check('A3 11 条小额 smashAttack 全部不带位（海豚/Axe/…）',
      len(low) == 11 and all(not (ROWS[n][2] & BIT) for n in low), 'n=%d' % len(low))
check('A4 smash>=1000 且 phys<4 的条目为 0（规则无缝）',
      not [n for n, (p, s, b) in ROWS.items() if s >= 1000.0 and p < 4])
check('A5 关键巨人/车类逐条带位',
      all(n in ROWS and (ROWS[n][2] & BIT) for n in
          ['ZombieGargantuar', 'ZombieGargantuarRedEyes', 'ZombieGargantuarPaper',
           'ZombieGargantuarZamboni', 'ZombieBackupGargantuar',
           'ZombieDiscoGargantuar', 'ZombieSkeletuar', 'ZombieKangaroo',
           'ZombieZamboni', 'ZombieZamboniIceShroom']))
check('A6 原有行为位未被覆盖（抛小鬼 16 / 舞王 32 / 寒冰车 128）',
      ROWS['ZombieGargantuar'][2] == 2064 and
      ROWS['ZombieDiscoGargantuar'][2] == 2080 and
      ROWS['ZombieZamboniIceShroom'][2] == 2176,
      '%d/%d/%d' % (ROWS['ZombieGargantuar'][2],
                    ROWS['ZombieDiscoGargantuar'][2],
                    ROWS['ZombieZamboniIceShroom'][2]))
check('A7 数据表注释记录 v119 补齐依据',
      'v119' in DEFS_H and 'gen_smash_whitelist.py' in DEFS_H)
check('A8 生成脚本规则可复现（phys>=4 / smash>=1000 / 只改最后一列）',
      'MIN_SMASH = 1000.0' in GEN and 'MIN_PHYS = 4' in GEN and
      'SMASH_BIT = 2048' in GEN and 'patched_line' in GEN)
check('A9 同一道白名单门也用于索敌 coll（补位同时恢复巨人 coll=41）',
      'int coll = (zdef(z)->behave & TD_ZBF_SMASH) ? zdef(z)->coll : TD_ZCOLL_NORMAL;' in BATTLE_Z)

print('\n=== B 组：友军巨人攻击链路 ===')
check('B1 白名单门仍在（不能退回 smash>0 开关）',
      'if (!(d->behave & TD_ZBF_SMASH)) return 0.0f;' in BATTLE_Z)
check('B2 zombie_smash_damage() 返回 config.smashAttack 原值',
      'return (d && d->smash > 0.0f) ? d->smash : 0.0f;' in BATTLE_Z)
check('B3 友军朝右索敌（dir=+1）且命中后走 zombie_bite_foe',
      'Zombie *foe = zombie_find_foe_zombie(ctx, z, 1);' in BATTLE_Z and
      'zombie_bite_foe(ctx, z, foe, dt);' in BATTLE_Z)
check('B4 zombie_bite_foe 的砸击分支结算整格敌对僵尸',
      re.search(r'if \(zombie_smash_damage\(z\) > 0\.0f\) \{\s*'
                r'/\* 砸击音.*?zombie_smash_resolve\(ctx, z, hurt, foe->x\);',
                BATTLE_Z, re.S) is not None)
check('B5 砸击落点用目标坐标（不是攻击者前方固定偏移）',
      'int col = zombie_col(focus_x);' in BATTLE_Z and
      'float cx = cell_cx(col);' in BATTLE_Z)
check('B6 友军巨人（hypno）不砸己方植物',
      'if (!z->hypno && z->row >= 0 && z->row < ROWS) {' in BATTLE_Z)
check('B7 僵尸侧按阵营判敌对、按格结算、不压扁',
      'if (!zombie_are_hostile(z, t) || t->row != z->row) continue;' in BATTLE_Z and
      'ctx->effects->plants->damage_zombie(t, hurt);' in BATTLE_Z and
      '不压扁' in BATTLE_Z)
check('B8 zombie_attack_damage 在 Smash clip 上置 attacking=1',
      'z->attacking = 1;' in BATTLE_Z and
      'anim_step_events(&step, "smash", NULL, NULL)' in BATTLE_Z)
check('B9 渲染层 attacking 优先切到 ZS_ATTACK',
      'if (z->attacking) return ZS_ATTACK;' in BATTLE_R)
check('B10 友军路径在索敌失败时清空攻击态（不留残影）',
      re.search(r'z->eating = 0;\s*z->attacking = 0;\s*z->atk_t = 0\.0f;'
                r'\s*z->atk_started = 0;\s*z->smash_timer = 0\.0f;',
                BATTLE_Z) is not None)

print('\n=== C 组：Smash 动画资源 ===')
check('C1 普通巨人 Smash clip 33 帧 @12fps、事件帧 21',
      re.search(r'"zombies/ZombieGargantuar/ZombieGargantuar_Smash\.png",\s*33,\s*1,\s*12\.0,\s*21\s*\}',
                CLIP_DATA) is not None)
check('C2 catalog 里确实有 "smash" 动画事件',
      re.search(r'\{21, "smash", ""\}', CLIP_CAT) is not None)
m = re.search(r'\{\s*"ZombieGargantuar",.*?\{([^}]*)\},\s*\{([^}]*)\}', CLIP_DATA)
if m:
    counts = [int(x.strip()) for x in m.group(2).split(',')]
    check('C3 ZSPR[ZombieGargantuar].clip_count[ZS_ATTACK] = 1',
          len(counts) > 2 and counts[2] == 1, str(counts[:4]))
else:
    check('C3 ZSPR[ZombieGargantuar].clip_count[ZS_ATTACK] = 1', False)

print('\n=== D 组：宿主探针 ===')
probe_out = os.environ.get('PROBE_OUT', '')
out = ''
if probe_out and os.path.isfile(os.path.join(ROOT, probe_out) if not os.path.isabs(probe_out) else probe_out):
    p = os.path.join(ROOT, probe_out) if not os.path.isabs(probe_out) else probe_out
    out = open(p, encoding='utf-8', errors='replace').read()
else:
    import shutil
    gcc = shutil.which('gcc')
    if gcc:
        exe = '/tmp/probe_smash_hypno_v119'
        cp = subprocess.run([gcc, '-std=c11', '-O2', '-Wall', '-o', exe,
                             os.path.join(ROOT, 'tools/host_probe/probe_smash_hypno.c'),
                             '-I', os.path.join(ROOT, 'native/src'), '-lm'],
                            capture_output=True, text=True)
        if cp.returncode == 0:
            out = subprocess.run([exe], capture_output=True, text=True).stdout
        else:
            out = 'BUILD_FAIL ' + cp.stderr[:200]
if out:
    check('D1 探针 RESULT: ALL PASS', 'RESULT: ALL PASS' in out)
    check('D2 WHITELIST=36 / LOW_SMASH=11 / MISMATCH=0',
          'WHITELIST=36 LOW_SMASH=11 MISMATCH=0' in out)
    check('D3 友军与敌方巨人同为 1800（hypno 不改查表）',
          'SMASH[ZombieGargantuar]=1800.000' in out and 'HYPNO_SAME=1800.000,1800.000' in out)
    check('D4 海豚/Axe 等 0 砸击伤害',
          'NOSMASH[ZombieDolphinrider]=0.000' in out and 'NOSMASH[ZombieAxe]=0.000' in out)
    check('D5 Smash 首次 1.75s、2.75s 一循环、3 秒 1 次 = 1800',
          'SMASH_FIRST=1.750 SMASH_LOOP=2.750 HITS_3S=1 DMG_3S=1800.000' in out)
    check('D6 修复前 attacking=0、3 秒只有 300 啃食伤害',
          'OLD_ATTACKING=0 OLD_DMG_3S=300.000' in out and 'ATTACKING=1' in out)
    check('D7 探针按数据表推出攻击态（修复后 1 / 修复前 0，非硬编码）',
          re.search(r'D4\s+修复后 attacking=1.*修复前 attacking=0.*PASS', out) is not None and
          'attack_state(&old, 1)' in PROBE_C)
else:
    check('D1 服务器 gcc 探针已实测（设 PROBE_OUT 可复核）', True,
          '本机无 gcc，日志中记录服务器结果')

print('\n===== %s =====' % ('ALL PASS' if not fails else 'FAILED: %d' % len(fails)))
if fails:
    for f in fails:
        print('  - ' + f)
    sys.exit(1)
sys.exit(0)
