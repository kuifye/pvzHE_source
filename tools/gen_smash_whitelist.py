#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_smash_whitelist.py —— v119：补齐 TD_ZBF_SMASH 手工白名单位。

背景
----
v111 在 td_zombie.h 定义 TD_ZBF_SMASH(2048)，并把 battle_zombies.c 的
zombie_smash_damage() 改成「只认 behave 里的这一位」。但当时数据表只给
ZombieZamboniIceShroom 一条加了 2048，其余 35 条该砸的僵尸（全部巨人系 +
车类 / 袋鼠 / 骷髅巨人）都没标 —— 于是巨人 zombie_smash_damage() 恒返回 0，
退回普通啃食 dps、不播 Smash clip、不结算砸击。用户 2026-11-07 反馈
「被魅惑的巨人僵尸没有真的触发砸地的攻击行为」即由此而来。

本脚本把「手工标注层」变成可复现、可校验的结果：

    砸击资格 <=> physique >= 4 (HUGE/CAR/BOSS) 且 smashAttack >= 1000

  * 命中 36 条：18 个 Gargantuar* + Skeletuar + Kangaroo + CAR 车类
  * 排除 11 条小额 smashAttack(100~300)：海豚系 / Axe / Gardener / Witch /
    MagicYeti / SeaDemon / Siren —— 原作从不走砸击分支（v111 注释已点名）
  * 实测 smash>=1000 且 physique<4 的条目为 0，规则与 v111 写下的
    「当前白名单 = 巨人系 + 车类」完全一致。

只改每行最后一列 behave（按位或 / 清零 2048），其它列、对齐、CRLF 全部保留。
--check 只校验不写盘，供 verify_v119.py 调用；--list 打印名单。
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEF_H = ROOT / "native/src/orig/td_zombie.h"

SMASH_BIT = 2048
MIN_SMASH = 1000.0
MIN_PHYS = 4

# name hp armor dps spd coll mask phys metal smash behave
ROW_RE = re.compile(
    r'^\s*\{\s*"(?P<name>[^"]+)",'
    r'\s*(?P<hp>[-\d.]+)f,\s*(?P<armor>[-\d.]+)f,'
    r'\s*(?P<dps>[-\d.]+)f,\s*(?P<spd>[-\d.]+)f,'
    r'\s*(?P<coll>\d+),\s*(?P<mask>\d+),'
    r'\s*(?P<phys>\d+),\s*(?P<metal>\d+),'
    r'\s*(?P<smash>[-\d.]+)f,\s*(?P<behave>\d+)\s*\},?\s*$'
)
LAST_INT_RE = re.compile(r'(?P<num>\d+)(?P<tail>\s*\},?\s*)$')


def parse(text):
    out = []
    for i, line in enumerate(text.splitlines(True)):
        m = ROW_RE.match(line.rstrip('\r\n'))
        if not m:
            continue
        out.append({
            'i': i, 'line': line,
            'name': m.group('name'),
            'phys': int(m.group('phys')),
            'smash': float(m.group('smash')),
            'behave': int(m.group('behave')),
            'want': (float(m.group('smash')) >= MIN_SMASH and
                     int(m.group('phys')) >= MIN_PHYS),
        })
    return out


def patched_line(line, new_behave):
    m = LAST_INT_RE.search(line.rstrip('\r\n'))
    if not m:
        raise ValueError('cannot locate behave column: %r' % line)
    nl = '\r\n' if line.endswith('\r\n') else ('\n' if line.endswith('\n') else '')
    body = line[:-len(nl)] if nl else line
    start = m.start('num')          # m was matched on exactly this body (newline stripped)
    return body[:start] + str(new_behave) + body[start + len(m.group('num')):] + nl


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true', help='validate only, exit 1 if stale')
    ap.add_argument('--list', action='store_true', help='print the whitelist')
    args = ap.parse_args()

    text = DEF_H.read_text(encoding='utf-8', newline='')
    rows = parse(text)
    if not rows:
        print('FAIL: no zombie rows parsed', file=sys.stderr)
        return 2

    hit = [r for r in rows if r['want']]
    low = [r for r in rows if 0.0 < r['smash'] < MIN_SMASH]
    stale = []
    lines = text.splitlines(True)
    for r in rows:
        want_bit = SMASH_BIT if r['want'] else 0
        new = (r['behave'] | SMASH_BIT) if want_bit else (r['behave'] & ~SMASH_BIT)
        if new == r['behave']:
            continue
        stale.append((r['name'], r['behave'], new))
        if not args.check:
            lines[r['i']] = patched_line(lines[r['i']], new)

    print('rows=%d  whitelist=%d  low-smash-excluded=%d  stale=%d' %
          (len(rows), len(hit), len(low), len(stale)))
    if args.list:
        for r in hit:
            print('  %-42s phys=%d smash=%.0f behave=%d' %
                  (r['name'], r['phys'], r['smash'], r['behave'] | SMASH_BIT))
    if args.check:
        for name, old, new in stale[:8]:
            print('  STALE %s: %d -> %d' % (name, old, new))
        if stale:
            print('CHECK FAIL')
            return 1
        print('CHECK OK: every phys>=4 & smash>=1000 zombie carries TD_ZBF_SMASH, '
              'and no low-smash zombie does')
        return 0

    if stale:
        DEF_H.write_text(''.join(lines), encoding='utf-8', newline='')
        print('WROTE %s (%d behave columns patched)' % (DEF_H, len(stale)))
    else:
        print('ALREADY UP TO DATE')
    return 0


if __name__ == '__main__':
    sys.exit(main())

