#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从 work/plant_full.json 生成「单次砸击/碾压伤害上限」数据表。

背景
----
杂交版巨人砸击不是普通扣血，而是 TowerDefenseCharacterInstance.cs:1484
SmashHurtApply() 里的：

    amount = (character is TowerDefensePlant) ? 100000.0 : num;
    ...
    return Hurt(amount, ..., damageLimit: smashHurt);

Hurt() (同文件 :1451) 用 `damageLimit` 把这一锤的伤害**封顶**：

    if (damageLimit >= 0) num = Mathf.Min(num, damageLimit * dealHurtScale);

* smashHurt = -1（默认，绝大多数植物）-> 不封顶，100000 一锤必杀；
* smashHurt > 0                        -> 每次砸击只扣这么多 HP，扛多次才死；
* smashHurt = 0                        -> AttackComponent.cs:3218
  IsSmashImmuneTarget 直接把该目标排除（免砸）。

同理 TowerDefenseZombieZamboni.cs:136-142 的冰车碾地刺用 `spikeHurt`
作为 damageLimit，巨人则走 smashHurt。两个字段互相独立，都要抽。

数据来源
--------
work/plant_full.json —— pck 内 Character Config 目录下各植物 .res 的覆盖值 +
C# 字段初值（由 tools/dump_plant_full.py 一类脚本产出）。

用法
----
    python3 tools/gen_plant_smash.py             # 写入 native/src/orig/td_plant_smash.h
    python3 tools/gen_plant_smash.py --dry-run   # 只报告，不落盘
"""
import argparse
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_JSON = os.path.join(ROOT, 'work', 'plant_full.json')
OUT_H = os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant_smash.h')


def collect(path):
    with open(path, encoding='utf-8') as f:
        data = json.load(f)
    rows = {}
    for name, cfg in data.items():
        if not isinstance(cfg, dict):
            continue
        smash = cfg.get('smashHurt', -1.0)
        spike = cfg.get('spikeHurt', -1.0)
        if smash is None:
            smash = -1.0
        if spike is None:
            spike = -1.0
        if float(smash) == -1.0 and float(spike) == -1.0:
            continue
        rows[name] = (float(smash), float(spike))
    return rows


def render(rows):
    out = []
    out.append('/* 自动生成，勿手改 —— tools/gen_plant_smash.py')
    out.append(' * 来源：work/plant_full.json（pck 内 Character Config 目录下各植物 .res）')
    out.append(' *')
    out.append(' * smashHurt : TowerDefenseCharacterConfig.cs:127 /')
    out.append(' *             TowerDefenseCharacterInstance.cs:1484 SmashHurtApply()')
    out.append(' *             -1 = 一锤必杀（100000 伤害不封顶），0 = 免砸，>0 = 单次伤害上限')
    out.append(' * spikeHurt : TowerDefenseZombieZamboni.cs:136-142 冰车碾地刺的 damageLimit')
    out.append(' * 两个字段独立；表外植物两个值都取默认 -1。')
    out.append(' */')
    out.append('#ifndef TD_PLANT_SMASH_H')
    out.append('#define TD_PLANT_SMASH_H')
    out.append('')
    out.append('#include <string.h>')
    out.append('')
    out.append('typedef struct { const char *name; float smash; float spike; } TdPlantSmashRow;')
    out.append('')
    out.append('static const TdPlantSmashRow TD_PLANT_SMASH[] = {')
    for name in sorted(rows):
        smash, spike = rows[name]
        out.append('\t{ %-30s %8.1ff, %8.1ff },' % ('"' + name + '",', smash, spike))
    out.append('};')
    out.append('#define TD_PLANT_SMASH_COUNT \\')
    out.append('\t((int)(sizeof(TD_PLANT_SMASH) / sizeof(TD_PLANT_SMASH[0])))')
    out.append('')
    out.append('static inline const TdPlantSmashRow *td_plant_smash_row(const char *name) {')
    out.append('\tif (!name) return 0;')
    out.append('\tfor (int i = 0; i < TD_PLANT_SMASH_COUNT; ++i)')
    out.append('\t\tif (!strcmp(TD_PLANT_SMASH[i].name, name)) return &TD_PLANT_SMASH[i];')
    out.append('\treturn 0;')
    out.append('}')
    out.append('')
    out.append('/* 单次砸击伤害上限；-1 = 无限（一锤必杀）。 */')
    out.append('static inline float td_plant_smash_hurt(const char *name) {')
    out.append('\tconst TdPlantSmashRow *r = td_plant_smash_row(name);')
    out.append('\treturn r ? r->smash : -1.0f;')
    out.append('}')
    out.append('')
    out.append('/* 冰车单次碾压地刺伤害上限；-1 = 无限（一次碾碎）。 */')
    out.append('static inline float td_plant_spike_hurt(const char *name) {')
    out.append('\tconst TdPlantSmashRow *r = td_plant_smash_row(name);')
    out.append('\treturn r ? r->spike : -1.0f;')
    out.append('}')
    out.append('')
    out.append('#endif /* TD_PLANT_SMASH_H */')
    return '\n'.join(out) + '\n'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    rows = collect(SRC_JSON)
    text = render(rows)
    print('plants with non-default smashHurt/spikeHurt: %d' % len(rows))
    for name in sorted(rows):
        smash, spike = rows[name]
        print('  %-28s smash=%8.1f spike=%8.1f' % (name, smash, spike))
    if args.dry_run:
        return 0
    os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
    with open(OUT_H, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('written: %s' % OUT_H)
    return 0


if __name__ == '__main__':
    sys.exit(main())
