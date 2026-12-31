#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v101 撑杆跳 / 跳跳僵尸的「高植物」判据回归。

背景
----
用户反馈：撑杆跳僵尸能直接跳过高坚果，机制和原作不符。

根因：`pb_is_tall()` 原来是一张手写的 4 条名字白名单，
    PlantFireTallnut / PlantHamburger / PlantIceTallnut / PlantSeaNut
注释还写着「只收录能进 115 株卡池的 4 种，其余 9 种无立绘上不了场」。
这个前提早就过期了 —— 卡池已 179 株，7 种 TALL 植物全在册，
而白名单**恰好漏掉了 PlantTallnut（高坚果本体）**、PlantTallnutPS、
PlantPumpkinFort。于是 `zombie_try_pole()` 在 Jump 的 "check" 帧
拿到 blocker 后 `pb_is_tall()` 返回 0，僵尸照跳不误。

原作判据（两份参考，结论一致）
------------------------------
1) PvZ1 反编译（杂交版逐函数 diff，00525dc0_Zombie_UpdateZombiePolevaulter.diff）：
       if (aPlant && (mSeedType == SEED_TALLNUT ||
                      mSeedType == SEED_GIANT_WALLNUT) &&
           !mBoard->GetLadderAt(col, row)) {
           PlayFoley(FOLEY_BONK);
           aJumpEnds = 1;
           AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, ...,
                          PARTICLE_TALL_NUT_BLOCK);
           mZombieHeight = HEIGHT_FALLING;
           mPosX = aPlant->mX;
           mPosY -= 30.0f;
       }
2) 杂交版 Godot 重写（TowerDefenseZombiePolevaulter.IsTallJumpBlocker）：
       candidate.instance.height >= CHARACTER_HEIGHT.TALL

移植版是杂交版数据（179 株、height 数值化），所以按第 2 条走：
查 `orig/td_plant_height.h`（tools/gen_plant_height.py 生成），
`height >= TALL(3)` 即算高植物。
"""
import json
import os
import re
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

BEHAVIOR = 'native/src/gameplay/plant_behavior.c'
HEIGHT_H = 'native/src/orig/td_plant_height.h'
GEN = 'tools/gen_plant_height.py'
ZOMBIES = 'native/src/battle/battle_zombies.c'
PLANT_H = 'native/src/orig/td_plant.h'
PLANT_FULL = 'work/plant_full.json'


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


def body_of(src, head, tail=None):
    """取 head 之后到 tail 之前的片段；不给 tail 就取到配对的右花括号。"""
    start = src.index(head)
    if tail is not None:
        return src[start:src.index(tail, start)]
    depth, i = 0, start
    while i < len(src):
        if src[i] == '{':
            depth += 1
        elif src[i] == '}':
            depth -= 1
            if depth == 0:
                return src[start:i + 1]
        i += 1
    raise AssertionError('unbalanced braces after %r' % head)


def height_table():
    """解析 td_plant_height.h 里的 { "Name", n } 行。"""
    src = read(HEIGHT_H)
    return {m.group(1): int(m.group(2))
            for m in re.finditer(r'\{\s*"(Plant\w+)"\s*,\s*(\d+)\s*\}', src)}


def main_table_names():
    """主表 TD_PLANTS[] 里所有 saveName。"""
    src = read(PLANT_H)
    body = body_of(src, 'static const TowerDefensePlantRow TD_PLANTS[]')
    return [m.group(1) for m in re.finditer(r'\{\s*"(Plant\w+)"\s*,', body)]


class TallHeightTable(unittest.TestCase):
    def test_table_is_generated_not_handwritten(self):
        """表必须带「自动生成，勿手改」头，否则又会被改成白名单。"""
        src = read(HEIGHT_H)
        self.assertIn('自动生成，勿手改', src)
        self.assertIn('tools/gen_plant_height.py', src)

    def test_table_has_all_explicit_heights(self):
        """plant_full.json 里声明了 height 的植物，表里一个都不能少。"""
        full = json.load(open(os.path.join(ROOT, PLANT_FULL), encoding='utf-8'))
        want = {n: int(v['height']) for n, v in full.items()
                if isinstance(v, dict) and v.get('height') is not None}
        got = height_table()
        self.assertEqual(len(want), len(got))
        for name, h in want.items():
            self.assertEqual(got.get(name), h, 'missing/wrong height: %s' % name)

    def test_tall_threshold_is_three(self):
        src = read(HEIGHT_H)
        self.assertIn('#define TD_HEIGHT_TALL   3', src)
        # 判据必须是 >= TALL，不是 == TALL（原作语义，且留了 MID 的余地）
        self.assertRegex(src, r'td_plant_height\(name\)\s*>=\s*TD_HEIGHT_TALL')
        # 表外植物必须落到 NORMAL，否则 282 株没声明高度的会被当成高植物
        self.assertIn('return TD_HEIGHT_NORMAL;', src)

    def test_every_tall_plant_in_main_table_is_marked(self):
        """核心回归：主表里 height==3 的每一株，表里都必须是 3。

        老白名单漏的 PlantTallnut / PlantTallnutPS / PlantPumpkinFort
        就是死在这一条上。
        """
        full = json.load(open(os.path.join(ROOT, PLANT_FULL), encoding='utf-8'))
        table = height_table()
        tall_in_main = [n for n in main_table_names()
                        if full.get(n, {}).get('height') == 3]
        self.assertEqual(len(set(tall_in_main)), 7,
                         '主表 TALL 植物数量变了，请复核: %s' % tall_in_main)
        for n in set(tall_in_main):
            self.assertGreaterEqual(table.get(n, 0), 3, 'not tall: %s' % n)

    def test_plain_tallnut_is_tall(self):
        """用户报的那一株。"""
        self.assertGreaterEqual(height_table().get('PlantTallnut', 0), 3)

    def test_wallnut_and_normal_plants_are_not_tall(self):
        """坚果墙没有 height 字段（取默认 NORMAL），不能被判成高植物。"""
        table = height_table()
        for n in ('PlantWallnut', 'PlantSunFlower', 'PlantPeashooter',
                  'PlantSeaStar'):
            self.assertLess(table.get(n, 0), 3, 'wrongly tall: %s' % n)

    def test_small_plants_are_not_tall(self):
        """height==1（SMALL）的 57 株 —— 地刺/睡莲/花盆等，撑杆跳要能过。"""
        full = json.load(open(os.path.join(ROOT, PLANT_FULL), encoding='utf-8'))
        table = height_table()
        small = [n for n in main_table_names()
                 if full.get(n, {}).get('height') == 1]
        self.assertGreater(len(small), 10)
        for n in small:
            self.assertLess(table.get(n, 0), 3, 'wrongly tall: %s' % n)


class TallJumpWiring(unittest.TestCase):
    def test_pb_is_tall_uses_data_table(self):
        src = read(BEHAVIOR)
        body = body_of(src, 'int pb_is_tall(int type)')
        self.assertIn('td_plant_is_tall(r->saveName)', body)
        # 名字白名单必须彻底消失，否则新加的高植物又会被漏
        self.assertNotIn('strcmp(n, "PlantFireTallnut")', body)
        self.assertNotIn('strcmp(n, "PlantIceTallnut")', body)
        self.assertNotIn('PlantSeaNut', body)

    def test_height_header_included(self):
        src = read(BEHAVIOR)
        self.assertIn('#include "orig/td_plant_height.h"', src)

    def test_pole_check_frame_still_stops_on_tall(self):
        """Jump 的 check 帧：拿到 blocker 且是高植物 -> 停在原地转 Walk。"""
        src = read(ZOMBIES)
        self.assertIn('Plant *blk = pole_lookahead(ctx, z, col, &pcol);', src)
        self.assertIn('if (blk && pb_is_tall(blk->type)) {', src)
        # 停下要落回走路状态，并且 pole_done 锁死（不能再跳第二次）
        body = body_of(src, 'if (blk && pb_is_tall(blk->type)) {')
        self.assertIn('z->pole_done = 1;', body)
        self.assertIn('z->pole_state = 0;', body)

    def test_pogo_uses_same_predicate(self):
        """跳跳僵尸碰到高植物要掉杆 —— 和撑杆跳共用判据。"""
        src = read(ZOMBIES)
        body = body_of(src, 'static int zombie_try_pogo(')
        self.assertIn('int tall = pb_is_tall(target->type);', body)
        self.assertIn('z->pogo = 0;', body)

    def test_generator_reads_height_field(self):
        src = read(GEN)
        self.assertIn("cfg.get('height')", src)
        self.assertIn('H_NORMAL, H_SMALL, H_MID, H_TALL = 0, 1, 2, 3', src)


PROBE = os.path.join(ROOT, 'tools', 'host_probe', 'build',
                     'tall_jump_probe.exe')


class TallJumpProbeRun(unittest.TestCase):
    """跑真函数：host 探针遍历主表 179 株，输出每株的 height 与判定。

    静态断言只能看代码形状，查不出「PlantTallnut 实际被判成什么」——
    这个 bug 就属于后者。宿主探针（MSVC 编译 native 源）跑的是同一份
    pb_is_tall() + 同一张数据表。
    """

    def setUp(self):
        if not os.path.exists(PROBE):
            self.skipTest('host 探针未编译：见 test_tall_jump_v101.py 顶部说明')

    def run_probe(self):
        import subprocess
        out = subprocess.run([PROBE], capture_output=True, text=True,
                             errors='replace', timeout=60)
        self.assertEqual(out.returncode, 0, out.stderr)
        return out.stdout

    def test_probe_reports_seven_tall_plants(self):
        out = self.run_probe()
        self.assertIn('TD_PLANT_COUNT = 179', out)
        self.assertIn('TALL_IN_TABLE = 7', out)

    def test_probe_marks_plain_tallnut(self):
        rows = {}
        for line in self.run_probe().splitlines():
            parts = line.split()
            if len(parts) >= 4 and parts[0].startswith('Plant'):
                rows[parts[0]] = parts[-1]
        for name in ('PlantTallnut', 'PlantTallnutPS', 'PlantPumpkinFort',
                     'PlantFireTallnut', 'PlantIceTallnut', 'PlantSeaNut',
                     'PlantHamburger'):
            self.assertEqual(rows.get(name), '1', 'not tall at runtime: %s' % name)
        for name in ('PlantPeashooter', 'PlantSunFlower', 'PlantPotatoMine',
                     'PlantCaltrop'):
            self.assertNotEqual(rows.get(name), '1',
                                'wrongly tall at runtime: %s' % name)


if __name__ == '__main__':
    unittest.main()
