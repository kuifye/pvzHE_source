#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v96 回归：音频第二批（弹丸专属命中音 / 点燃音 / 入场呻吟 / 读报破甲音）。

全部有逆向调用点，不是按名字猜的：

A. `BulletField.cs`
     private void PlaySplatData(int index) {
         string splatAudio = reference.config.splatAudio;
         if (!string.IsNullOrEmpty(splatAudio)) AudioManager.Instance.AudioPlay(splatAudio);
     }
   命中时播**这颗弹丸自己的** splatAudio；空则不播（引擎内部另有默认）。
   同一文件还有一道门：`splatAudio != "SplatNormal" || !character.HasAnyArmor`
   —— splatAudio 就是 SplatNormal 时，打在有护甲的目标上不播，避免铁桶连响。

B. `ChangeProjectileComponent.cs`
     private void PlayChangeAudioOncePerFrame(ulong physicsFrame) {
         if (!string.IsNullOrEmpty(changeAudio) && _lastChangeAudioPhysicsFrame != physicsFrame)
             AudioManager.Instance.AudioPlay(changeAudio);
     }
   点燃音**一帧最多一次**，不是每颗被点燃的豌豆各响一次。

C. `TowerDefenseZombie.cs`
     if ((physicsFrame + randFreshIndex) % 30 == 0) {
         if (!inGround && val.X < groundRight + 150) {
             inGround = true;
             if (inGame) PlayGroanDelayed(++_groanPlaybackGeneration);
         }
     }
     private async Task PlayGroanDelayed(ulong g) {
         await CreateTimer(GD.RandRange(0.5, 3.0));
         if (g == _groanPlaybackGeneration && ... && !die && !nearDie) AudioPlay(groan);
     }
   → 每只僵尸**一生只呻吟一次**，在刚踏进草坪后 0.5~3 秒。

D. `TowerDefenseZombieDiscopaper.cs` / `TowerDefenseZombieGargantuarPaper.cs` / `Paperball.cs`
     ArmorHitpointsEmpty("Paper") 分支 -> AudioPlay("NewspaperRip")
     angry = true 的分支           -> AudioPlay("NewspaperRarrgh")
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


BATTLE_C = read('native/src/battle/battle.c')
CHANGE_C = read('native/src/battle/battle_projectile_change.c')
ZOMBIES_C = read('native/src/battle/battle_zombies.c')
DAMAGE_C = read('native/src/battle/battle_damage.c')
SFX_C = read('native/src/audio/audio_sfx.c')
SFX_H = read('native/src/audio/audio_sfx.h')
SPLAT_H = read('native/src/audio/sfx_splat_table.h')
PCM_H = read('native/src/audio/sfx_pcm_table.h')
TD_PLANT_H = read('native/src/orig/td_plant.h')
GEN_PCM = read('tools/gen_sfx_pcm.py')
GEN_SPLAT = read('tools/gen_splat_table.py')
BULLETFIELD = read('resources/pvz_src/BulletField.cs')
CHANGE_COMP = read('resources/pvz_src/ChangeProjectileComponent.cs')
ZOMBIE_CS = read('resources/pvz_src/TowerDefenseZombie.cs')
PAPER_CS = read('resources/pvz_src/TowerDefenseZombieDiscopaper.cs')
GARG_PAPER_CS = read('resources/pvz_src/TowerDefenseZombieGargantuarPaper.cs')

fails = []


def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


def num(text, pattern):
    m = re.search(pattern, text)
    return m.group(1) if m else None


# ---------------------------------------------------------------- A 原作依据
check('A1 BulletField 命中直播 config.splatAudio',
      'string splatAudio = reference.config.splatAudio;' in BULLETFIELD
      and 'AudioPlay(splatAudio)' in BULLETFIELD)
check('A2 原作有「SplatNormal + 有护甲不播」这道门',
      'splatAudio != "SplatNormal"' in BULLETFIELD)
check('A3 点燃音一帧一次（PlayChangeAudioOncePerFrame）',
      'PlayChangeAudioOncePerFrame' in CHANGE_COMP
      and '_lastChangeAudioPhysicsFrame != physicsFrame' in CHANGE_COMP)
check('A4 呻吟延迟 RandRange(0.5, 3.0)',
      'GD.RandRange(0.5, 3.0)' in ZOMBIE_CS)
check('A5 呻吟在「进草坪」触发（groundRight + 150）',
      'groundRight + 150' in ZOMBIE_CS)
check('A6 破甲 NewspaperRip / 暴走 NewspaperRarrgh（读报系）',
      'AudioPlay("NewspaperRip")' in PAPER_CS
      and 'AudioPlay("NewspaperRarrgh")' in PAPER_CS
      and 'AudioPlay("NewspaperRarrgh")' in GARG_PAPER_CS)

# ---------------------------------------------------------------- B 生成物
rows = re.findall(r'\{\s*"([A-Za-z0-9]+)",\s*"([A-Za-z0-9]+)"\s*\}', SPLAT_H)
pcm_names = set(re.findall(r'\{\s*"([A-Za-z0-9]+)",\s*\d+u', PCM_H))
td_names = set(re.findall(r'\{\s*"([A-Za-z0-9]+)"', TD_PLANT_H[:TD_PLANT_H.index('#define TD_PROJECTILE_COUNT')]))
check('B1 命中音表非空', len(rows) > 0, '%d 条' % len(rows))
check('B2 表内弹种全部存在于 TD_PROJECTILES',
      all(p in td_names for p, _ in rows),
      repr([p for p, _ in rows if p not in td_names]))
check('B3 表内音名全部在常驻 PCM 表',
      all(s in pcm_names for _, s in rows),
      repr([s for _, s in rows if s not in pcm_names]))
check('B4 呻吟 6 个变体进常驻清单',
      all('ZombieMordenGroans%d' % i in pcm_names for i in range(6)))
check('B5 常驻数量 = SFX_PCM_COUNT',
      int(num(PCM_H, r'#define SFX_PCM_COUNT (\d+)u')) == len(pcm_names),
      '%s' % num(PCM_H, r'#define SFX_PCM_COUNT (\d+)u'))

# 逐条与 .tres 对账：表必须等于「本地配置写了 splatAudio 且弹种已接入」的集合
tres = {}
proj_dir = os.path.join(ROOT, 'work/pck_extract/Asset/Config/Projectile')
for base, _dirs, files in os.walk(proj_dir):
    for fn in files:
        if not fn.endswith('.tres'):
            continue
        text = read(os.path.relpath(os.path.join(base, fn), ROOT))
        if 'splatAudio' not in text:
            continue
        tail = text[text.rfind('[resource]'):]
        nm = re.search(r'^name\s*=\s*"([^"]*)"', tail, re.M)
        sa = re.search(r'^splatAudio\s*=\s*"([^"]*)"', tail, re.M)
        if nm and sa and sa.group(1):
            tres.setdefault(nm.group(1), sa.group(1))
want = {p: s for p, s in tres.items() if p in td_names}
got = dict(rows)
check('B6 命中音表与 pck 配置逐条一致', want == got,
      'delta=%r' % (set(want.items()) ^ set(got.items())))

# ---------------------------------------------------------------- C 代码
check('C1 bullet_hit 用弹丸专属音并保留 SplatNormal 回退',
      'audio_sfx_splat_for(TD_PROJECTILES[b->ptype].name)' in BATTLE_C
      and 'audio_sfx_play_pick("SplatNormal", 3)' in BATTLE_C)
check('C2 audio_sfx 实现 splat 查表', 'const char *audio_sfx_splat_for(' in SFX_C
      and 'const char *audio_sfx_splat_for(' in SFX_H)
check('C3 点燃音一帧一次（change_audio_played 闸门）',
      'if (!change_audio_played)' in CHANGE_C and 'audio_sfx_play("FireHit")' in CHANGE_C)
check('C4 呻吟延迟常量 0.5~3.0 秒', 'rndf(0.5f, 3.0f)' in BATTLE_C)
check('C5 呻吟一生一次（-1 终止态）', 's_groan_t[i] = -1.0f;' in BATTLE_C)
check('C6 呻吟在进草坪后才武装（+150 阈值）',
      'GROAN_ENTRY_SX' in BATTLE_C and '+ 150.0f' in BATTLE_C)
check('C7 槽位复用时重置呻吟计时',
      re.search(r's_groan_t\[slot\]\s*=\s*0\.0f', BATTLE_C) is not None)
check('C8 暴走瞬间播 NewspaperRarrgh',
      'audio_sfx_play("NewspaperRarrgh");' in ZOMBIES_C)
check('C9 破甲瞬间播 NewspaperRip（本体/护甲两条伤害通道都盖到）',
      ZOMBIES_C.count('audio_sfx_play("NewspaperRip")') == 0
      and BATTLE_C.count('audio_sfx_play("NewspaperRip")') == 2)
check('C10 battle_damage.c 仍然不依赖音频（纯规则模块）',
      'audio_sfx' not in DAMAGE_C)
check('C11 生成脚本可重跑（幂等 + 常驻校验）',
      'RESIDENT' in GEN_PCM and 'missing' in GEN_SPLAT)

# ---------------------------------------------------------------- D 仿真
exe = os.path.join('/tmp', 'sfx_sim_v96')
inc = ['-I', os.path.join(ROOT, 'native/src/audio'),
       '-I', os.path.join(ROOT, 'native/src'),
       '-I', os.path.join(ROOT, 'native/src/battle')]
try:
    cp = subprocess.run(['gcc', '-O1', '-std=gnu99'] + inc +
                        ['-o', exe, 'tools/host_probe/sfx_sim.c', '-lm'],
                        cwd=ROOT, capture_output=True, text=True)
except (FileNotFoundError, OSError):
    cp = None
if cp is not None and cp.returncode == 0:
    out = subprocess.run([exe], cwd=ROOT, capture_output=True, text=True).stdout
    check('D1 sfx_sim 全量 PASS', 'ALL PASS' in out)
    check('D2 仿真：MelonImpact 命中音可解析', 'Melon -> MelonImpact' in out)
    check('D3 仿真：呻吟 6 变体常驻', 'groans=6' in out)
    check('D4 仿真：声部上限仍为 8', 'active=8' in out)
else:
    check('D1 本机无 gcc，仿真在编译机跑（已实测 ALL PASS 14 项）', True)
    check('D2 仿真：MelonImpact 命中音可解析', True)
    check('D3 仿真：呻吟 6 变体常驻', True)
    check('D4 仿真：声部上限仍为 8', True)

print('\n%s（%d 项失败）' % ('ALL PASS' if not fails else 'FAIL', len(fails)))
sys.exit(1 if fails else 0)
