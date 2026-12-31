#!/usr/bin/env python3
"""v97（音频第三批）校验。

查四件事：
  A. 代码里每个 audio_sfx_play("X") / play_pick("Base", n) 的音名都在常驻表里
     —— 名字写错或忘了加 RESIDENT 会静默无声，这条必须 0 失败。
  B. 植物爆炸音表（sfx_plant_table.h）与 pck 里的 ExplodeDefinition.res 逐条对账。
  C. 每个爆炸音条目都在常驻表里。
  D. 15 个新挂点确实落到了预期文件里。
"""
from __future__ import annotations

import glob
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AUDIO = os.path.join(ROOT, 'native/src/audio')
BATTLE = os.path.join(ROOT, 'native/src/battle')
fails = []


def ok(cond, msg):
    print(('  PASS  ' if cond else '  FAIL  ') + msg)
    if not cond:
        fails.append(msg)


def main() -> int:
    table = open(os.path.join(AUDIO, 'sfx_pcm_table.h'), encoding='utf-8').read()
    resident = set(re.findall(r'\{ "([A-Za-z0-9]+)"', table))
    print('常驻音效 %d 个' % len(resident))

    # ---- A. 代码里用到的名字
    print('\nA. 播放名 <-> 常驻表')
    used = set()
    for f in glob.glob(os.path.join(ROOT, 'native/src/**/*.c'), recursive=True):
        txt = open(f, encoding='utf-8', errors='ignore').read()
        for m in re.finditer(r'audio_sfx_play(?:_vol)?\(\s*"([A-Za-z0-9]+)"', txt):
            used.add(m.group(1))
        for m in re.finditer(r'audio_sfx_play_pick\(\s*"([A-Za-z0-9]+)"\s*,\s*(\d+)', txt):
            base, n = m.group(1), int(m.group(2))
            for i in range(n):
                used.add('%s%d' % (base, i))
    # 植物爆炸音表里引用的名字也算「用到」
    ptxt = open(os.path.join(AUDIO, 'sfx_plant_table.h'), encoding='utf-8').read()
    used |= set(re.findall(r'\{ "[A-Za-z0-9]+", "([A-Za-z0-9]+)" \}', ptxt))
    # 查表回退值
    used |= {'ExplodeJalapeno', 'ExplodeCherrybomb'}
    miss = sorted(used - resident)
    ok(not miss, '全部 %d 个播放名都在常驻表里%s' %
       (len(used), '' if not miss else '（缺：%s）' % ' '.join(miss)))

    # ---- B. 爆炸音表 vs .res
    print('\nB. 植物爆炸音表 vs ExplodeDefinition.res')
    reg = set(json.load(open(os.path.join(ROOT, 'assets-src/audio/sfx_table.json'),
                             encoding='utf-8')))
    plants_txt = open(os.path.join(ROOT, 'native/src/orig/td_plant.h'),
                      encoding='utf-8', errors='ignore').read()
    i = plants_txt.index('TD_PLANTS[]')
    j = plants_txt.find('};', i)
    plants = set(re.findall(r'\{ "([A-Za-z0-9]+)"', plants_txt[i:j]))
    expect = {}
    for f in glob.glob(os.path.join(
            ROOT, 'work/pck_extract/.godot/exported/gameplay/**/*ExplodeDefinition.res'),
            recursive=True):
        base = os.path.basename(f)[:-4]
        m = re.match(r'^TowerDefense(Plant[A-Za-z0-9]+)ExplodeDefinition$', base)
        if not m:
            continue
        out = subprocess.run(['strings', '-n', '4', f],
                             capture_output=True, text=True).stdout.split()
        hits = sorted({t for t in out
                       if t in reg and t.startswith(('Explode', 'Mine', 'Explosion'))})
        if hits and m.group(1) in plants:
            expect[m.group(1)] = hits[0]
    got = dict(re.findall(r'\{ "([A-Za-z0-9]+)", "([A-Za-z0-9]+)" \}', ptxt))
    ok(got == expect, '逐条一致（表 %d 条 / 源 %d 条）' % (len(got), len(expect)))
    for k in sorted(set(got) | set(expect)):
        if got.get(k) != expect.get(k):
            print('       差异 %s: 表=%s 源=%s' % (k, got.get(k), expect.get(k)))

    # ---- C. 爆炸音常驻
    print('\nC. 爆炸音常驻')
    ok(set(got.values()) <= resident, '表里 %d 种爆炸音全部常驻（%s）'
       % (len(set(got.values())), ' '.join(sorted(set(got.values())))))

    # ---- D. 挂点
    print('\nD. 新挂点落位')


    def has(path, needle, label):
        txt = open(path, encoding='utf-8', errors='ignore').read()
        ok(needle in txt, label)

    has(os.path.join(BATTLE, 'battle_plants.c'),
        'audio_sfx_play(audio_sfx_explode_for(d->saveName', '爆炸音：灰烬/接触引爆')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("Frozen")', '冰冻：Frozen')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("BigChomp")', '大嘴花：BigChomp')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("Magnet")', '磁力：Magnet')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("Blover")', '三叶草：Blover')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("Spike")', '地刺：Spike')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("CobLaunch")', '玉米炮：CobLaunch')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("Fume")', '喷菇：Fume')
    has(os.path.join(BATTLE, 'battle_plants.c'), 'audio_sfx_play("GraveBusterChomp")', '墓碑：GraveBusterChomp')
    has(os.path.join(BATTLE, 'battle_zombies.c'), 'audio_sfx_play("Gulp")', '啃死植物：Gulp')
    has(os.path.join(BATTLE, 'battle_zombies.c'), 'audio_sfx_explode_for(pb_save_name(target->type)', '亡语爆炸音（啃死）')
    has(os.path.join(BATTLE, 'battle.c'), 'GargantuarDeath', '巨人死亡音')
    has(os.path.join(BATTLE, 'battle.c'), 'audio_sfx_explode_for(pb_save_name(p->type)', '亡语爆炸音（子弹）')
    has(os.path.join(BATTLE, 'battle_wave.c'), 'audio_sfx_play("WaveFinal")', '终波：WaveFinal')
    has(os.path.join(BATTLE, 'battle_wave.c'), 'audio_sfx_play("WaveHugeBegin")', '大波号角：WaveHugeBegin')
    has(os.path.join(ROOT, 'native/src/app.c'), 'audio_sfx_play("ShopOpen")', '商店：ShopOpen')
    has(os.path.join(ROOT, 'native/src/app.c'), 'audio_sfx_play("ShopClose")', '商店：ShopClose')

    print('\n%s：%d 项失败' % ('FAIL' if fails else 'ALL PASS', len(fails)))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
