#!/usr/bin/env python3
"""生成「植物 -> 爆炸音」表：native/src/audio/sfx_plant_table.h

数据来源（全部可逆查，没有一条是猜的）：
  1) pck 里每株植物可能有独立的 ExplodeComponentDefinition 资源
     `.godot/exported/gameplay/**/TowerDefense<PlantXxx>ExplodeDefinition.res`，
     里面的 `explodeAudio` 字段就是该植物的爆炸音；
     .res 是二进制，用 strings 取字符串后与音频注册表（124 条逻辑名）求交集，
     交集里以 Explode/Mine/Explosion 开头的那个就是 explodeAudio。
  2) 字段没写的时候用的是**默认值**：
     ExplodeComponentDefinition.cs:143  `explodeAudio { get; set; } = "ExplodeCherrybomb"`
     —— 所以「表里没有」= 播 ExplodeCherrybomb，由 C 侧兜底，不在表里铺 100 行默认值。
  3) 火焰型（整行/整列/十字/斜线）另有一路音：
     TowerDefenseCharacter.PlayFireExplodeEffects() -> AudioPlay("ExplodeJalapeno")
     （TowerDefenseCharacter.cs:6395-6399，由 CreateJalapenoFire 的三个变体调用），
     由 C 侧按 explodeMethod 判定，不进这张表。

只保留能对上 TD_PLANTS 的条目（别的植物移植版没有卡，生成了也是死条目）。
"""
from __future__ import annotations

import glob
import json
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXTRACT = os.path.join(ROOT, 'work/pck_extract')
REGISTRY = os.path.join(ROOT, 'assets-src/audio/sfx_table.json')
PLANT_HDR = os.path.join(ROOT, 'native/src/orig/td_plant.h')
OUT = os.path.join(ROOT, 'native/src/audio/sfx_plant_table.h')

NAME_RE = re.compile(r'^TowerDefense(Plant[A-Za-z0-9]+)ExplodeDefinition$')


def audio_names() -> set[str]:
    return set(json.load(open(REGISTRY, encoding='utf-8')))


def plant_names() -> set[str]:
    txt = open(PLANT_HDR, encoding='utf-8', errors='ignore').read()
    i = txt.index('TD_PLANTS[]')
    j = txt.find('};', i)
    return set(re.findall(r'\{ "([A-Za-z0-9]+)"', txt[i:j]))


def strings_of(path: str) -> list[str]:
    return subprocess.run(['strings', '-n', '4', path],
                          capture_output=True, text=True).stdout.split()


def main() -> int:
    reg = audio_names()
    plants = plant_names()
    files = sorted(glob.glob(os.path.join(
        EXTRACT, '.godot/exported/gameplay/**/*ExplodeDefinition.res'), recursive=True))
    if not files:
        print('! 找不到 ExplodeDefinition.res，先跑 pck 抽取')
        return 1

    rows: dict[str, str] = {}
    skipped: list[str] = []
    for f in files:
        base = os.path.basename(f)[:-4]
        m = NAME_RE.match(base)
        if not m:
            continue          # 僵尸/墓碑/炸弹的定义，不属于植物卡
        plant = m.group(1)
        hits = sorted({t for t in strings_of(f)
                       if t in reg and t.startswith(('Explode', 'Mine', 'Explosion'))})
        if not hits:
            continue          # 用默认值 ExplodeCherrybomb
        if plant not in plants:
            skipped.append(f'{plant}({hits[0]})')
            continue
        if len(hits) > 1:
            print(f'! {plant} 命中多个音频 {hits}，取第一个')
        rows[plant] = hits[0]

    lines = [
        '/* sfx_plant_table.h —— 生成物，勿手改',
        ' * 来源：tools/gen_plant_sfx.py（读 pck 里的 ExplodeDefinition.res）',
        ' * 语义：植物的「爆炸音」显式覆盖表。表里没有 = 用默认 ExplodeCherrybomb；',
        ' *       火焰型（整行/整列/十字/斜线）由 audio_sfx_explode_for() 判成 ExplodeJalapeno。',
        ' */',
        '#ifndef SFX_PLANT_TABLE_H',
        '#define SFX_PLANT_TABLE_H',
        '',
        'typedef struct {',
        '\tconst char *plant;   /* TD_PLANTS[].saveName */',
        '\tconst char *sfx;     /* 音频逻辑名 */',
        '} SfxPlantSound;',
        '',
        f'#define SFX_PLANT_SOUND_COUNT {len(rows)}u',
        '',
        'static const SfxPlantSound SFX_PLANT_SOUND[SFX_PLANT_SOUND_COUNT] = {',
    ]
    for plant in sorted(rows):
        lines.append(f'\t{{ "{plant}", "{rows[plant]}" }},')
    lines += ['};', '', '#endif /* SFX_PLANT_TABLE_H */', '']
    open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))

    print(f'写出 {os.path.relpath(OUT, ROOT)}：{len(rows)} 条')
    for plant in sorted(rows):
        print(f'  {plant:28s} -> {rows[plant]}')
    if skipped:
        print(f'跳过（移植版无此卡）{len(skipped)}：', ' '.join(skipped))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
