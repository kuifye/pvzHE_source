#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成僵尸「buff 免疫位」表（v190）。

## 数据出处

杂交版每个僵尸配置 `TowerDefenseZombie*.res` 都有一个 `unUseBuffFlags` 字段，
语义是 `CHARACTER_BUFF_FLAGS` 的位掩码（TowerDefenseEnum.cs:80）：

    1 ICESPEEDDOWN / 2 FROZEN / 4 BUTTER / 8 HYPNOSES / 16 REDHEAT /
    32 DIZZINESS / 64 POISONING / 128 GARLIC / 256 SLEEP / 512 BLOW /
    1024 CHERRY / 2048 SQUID / 4096 EMP / 8192 MAGICIMMOBILIZE

取 `-1` = 全部免（例如死灵法师三兄弟、骷髅、骷髅小鬼：图鉴写「免疫所有控制和
负面效果」）；取 `-4097` = 除 EMP 外全免（机械僵尸 / 全息投影）；取 `6` =
只免 FROZEN|BUTTER（气球系）；`8199` = 8192+4+2+1（安眠术士 / 时间术士：
免减速、冻结、普通黄油，但吃魔法定身）。

工程此前没有任何免疫位：法师/骷髅会被冻、被减速、被魅惑，与杂交版不一致。
这里把数据表原样搬进来，判定用 `td_zombie_immune(name, bit)`。

## 用法

    PYTHONPATH=tools python tools/gen_zombie_buff_immune.py          # 写入
    PYTHONPATH=tools python tools/gen_zombie_buff_immune.py --check  # 只校验

`--check` 供 build.sh / 自检脚本用：表与 pck 不一致就非零退出。
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pvztool.formats.pck_tool import Pck
from pvztool.animation.anime_extract import parse_res

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
OUT = os.path.join(ROOT, 'native/src/orig/td_zombie_buff_immune.h')

HEADER = '''/* td_zombie_buff_immune.h —— 由 tools/gen_zombie_buff_immune.py 生成，勿手改。
 *
 * 杂交版 TowerDefenseZombie*.res 的 unUseBuffFlags 原样搬运：位定义见
 * TowerDefenseEnum.cs 的 CHARACTER_BUFF_FLAGS，负数表示「按位取反后全免」，
 * 所以判定必须用 `flags & bit`（-1 & 2 == 2，-4097 & 4096 == 0）。
 *
 * 只收录配置里真的写了这个字段的 %d 种；其余一律 0 = 什么都吃。
 * 数据源：Asset/Anime/Character/Zombie/<章节>/<种类>/Config/TowerDefenseZombie*.res
 */
#ifndef TD_ZOMBIE_BUFF_IMMUNE_H
#define TD_ZOMBIE_BUFF_IMMUNE_H

#include <string.h>

/* CHARACTER_BUFF_FLAGS（TowerDefenseEnum.cs:80），名字与游戏源码一致。 */
#define TD_BUF_ICESPEEDDOWN   1
#define TD_BUF_FROZEN         2
#define TD_BUF_BUTTER         4
#define TD_BUF_HYPNOSES       8
#define TD_BUF_REDHEAT       16
#define TD_BUF_DIZZINESS     32
#define TD_BUF_POISONING     64
#define TD_BUF_GARLIC       128
#define TD_BUF_SLEEP        256
#define TD_BUF_BLOW         512
#define TD_BUF_CHERRY      1024
#define TD_BUF_SQUID       2048
#define TD_BUF_EMP         4096
#define TD_BUF_MAGIC_IMMOBILIZE 8192
#define TD_BUF_ALL         (-1)

typedef struct {
\tconst char *name;
\tint flags;
} TdBuffImmune;

#define TD_ZOMBIE_BUFF_IMMUNE_COUNT %d

static const TdBuffImmune TD_ZOMBIE_BUFF_IMMUNE[TD_ZOMBIE_BUFF_IMMUNE_COUNT] = {
%s};

/* 名字 -> 免疫位；没收录返回 0（什么都吃）。 */
static inline int td_zombie_buff_flags(const char *name) {
\tint i;
\tif (!name) return 0;
\tfor (i = 0; i < TD_ZOMBIE_BUFF_IMMUNE_COUNT; ++i) {
\t\tif (!strcmp(TD_ZOMBIE_BUFF_IMMUNE[i].name, name))
\t\t\treturn TD_ZOMBIE_BUFF_IMMUNE[i].flags;
\t}
\treturn 0;
}

/* 单点判定：该僵尸是否免疫 bit 这一类 buff。 */
static inline int td_zombie_immune(const char *name, int bit) {
\treturn (td_zombie_buff_flags(name) & bit) != 0;
}

#endif
'''


def scan():
    pck = Pck(PCK)
    rows = []
    for e in pck.entries:
        n = e['path']
        b = os.path.basename(n)
        if not n.endswith('.res') or not b.startswith('TowerDefenseZombie'):
            continue
        if 'DamagePoint' in n or 'Armor' in n or 'Component' in n:
            continue
        try:
            props = parse_res(pck.read(e))
        except Exception:
            continue
        d = props.get('__dict__', props)
        if 'unUseBuffFlags' not in d:
            continue
        rows.append((b[len('TowerDefense'):-4], int(d['unUseBuffFlags'])))
    pck.close()
    # 同名配置可能出现在多个章节目录（内容一致）；保留最小 flags 先出现的，去重。
    uniq = {}
    for name, flags in rows:
        uniq.setdefault(name, flags)
    return sorted(uniq.items())


def render(rows):
    lines = []
    for name, flags in rows:
        lines.append('\t{ "%s", %d },\n' % (name, flags))
    return HEADER % (len(rows), len(rows), ''.join(lines))


def main():
    check = '--check' in sys.argv[1:]
    if not os.path.exists(PCK):
        print('ERROR: pck missing: %s' % PCK, file=sys.stderr)
        return 2
    text = render(scan())
    if check:
        if not os.path.exists(OUT):
            print('ERROR: %s missing; run gen_zombie_buff_immune.py' % OUT, file=sys.stderr)
            return 1
        cur = open(OUT, encoding='utf-8').read()
        if cur != text:
            print('ERROR: %s 与 pck 不一致；重跑 gen_zombie_buff_immune.py' % OUT,
                  file=sys.stderr)
            return 1
        print('OK: zombie buff immunity table matches pck')
        return 0
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('wrote %s' % OUT)
    return 0


if __name__ == '__main__':
    sys.exit(main())
