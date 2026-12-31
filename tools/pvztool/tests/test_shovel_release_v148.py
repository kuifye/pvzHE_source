"""v148：铲子拖选改成「只选不铲」，手腕抬起那一格才落铲。

用户 2026-11-09 报：拖选被做成了「拖到哪里铲到哪里」。他要的是按住划过去
只做选择，松开手的一瞬间才把选中的那一株铲掉 —— 也就是和种植一致的
「按下预览、松手提交」。v143 的实现是按下即铲、每进入一个新格再铲一次、
抬手再补最后一格（`shovel_drag_row/col` 只管去重），一次手势能铲掉一路。

改成：
  · 按下：只开手势（`shovel_drag = 1`），不碰任何植物；
  · 按住移动：只更新 `cursor_row/col`，高亮跟着手指走；
  · 抬起：`shovel_dig_cell()` 唯一一次调用，只结算落点那一格；
  · 铲到手才自动收铲子，抬在空地 / 草坪外则铲子继续留在手里。

探针 `tools/host_probe/shovel_release_probe.c` 直接喂 tap/holding/released
三帧给 battle_input_update()，动作层用最小替身，锁的就是这条控制流。
"""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT, native_include_flags, native_source

INPUT = ROOT / 'native/src/battle/battle_input.c'
HEADER = ROOT / 'native/src/battle/battle_internal.h'


class ShovelReleaseSource(unittest.TestCase):
    def setUp(self):
        self.s = INPUT.read_text(encoding='utf-8')

    def _branch(self, start, end):
        i = self.s.index(start)
        return self.s[i:self.s.index(end, i)]

    def test_press_on_lawn_does_not_dig(self):
        body = self._branch('} else if (world->shovel) {', '} else if (world->cannon_armed) {')
        self.assertNotIn('battle_actions_dig', body, '按下就铲 = 又回到拖到哪铲到哪')
        self.assertIn('world->shovel_drag = 1;', body)

    def test_holding_only_moves_cursor(self):
        body = self._branch('if (frame->holding && (world->drag_mode || world->shovel_drag)) {',
                            '/* ---- 触摸：抬起 ---- */')
        self.assertNotIn('shovel_dig_cell', body)
        self.assertNotIn('battle_actions_dig', body)
        self.assertIn('world->cursor_row = r;', body)

    def test_release_is_the_only_dig_site(self):
        self.assertEqual(self.s.count('shovel_dig_cell(&actions, world, r, c);'), 1,
                         '一手只能落一次铲')
        i = self.s.index('if (world->shovel_drag) {')
        self.assertGreater(i, self.s.index('if (frame->released) {'))

    def test_no_drag_dedupe_fields_left(self):
        head = HEADER.read_text(encoding='utf-8')
        self.assertIn('int shovel_drag;', head)
        self.assertIn('int shovel_drag_dug;', head)
        self.assertNotIn('shovel_drag_row', head, '去重字段随「逐格落铲」一起删掉')
        self.assertNotIn('shovel_drag_row', self.s)


class ShovelReleaseProbe(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_probe(self):
        with tempfile.TemporaryDirectory(prefix='pvz-shovel-') as tmp:
            exe = Path(tmp) / 'shovel-probe'
            cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w',
                   '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                   *native_include_flags(ROOT),
                   '-I' + str(ROOT / 'native/src/audio'),
                   '-I' + str(ROOT / 'tools/host_probe/stub'),
                   str(ROOT / 'tools/host_probe/shovel_release_probe.c'),
                   str(native_source('battle_input.c', ROOT)),
                   '-lm', '-o', str(exe)]
            subprocess.run(cmd, check=True, capture_output=True)
            out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
        # 按下 / 按住划过：一格都不动
        self.assertIn('drag  press/keep: alive(2,3)=1 alive(2,4)=1 dig_calls=0', out)
        # 松手：只铲落点，途中划过的不动，铲到即收
        self.assertIn('drag  release@(2,4): alive(2,3)=1 alive(2,4)=0 dig_calls=1 shovel=0', out)
        # 划过植物但抬在空地：什么都不铲，铲子留在手里
        self.assertIn('pass  release@empty: alive(2,3)=1 dig_calls=0 shovel=1', out)
        # 同格按下抬起（点铲）仍然铲
        self.assertIn('tap   release@same: alive(2,3)=0 dig_calls=1 shovel=0', out)
        # 抬在 UI 区：不铲
        self.assertIn('off   release@ui: alive(2,3)=1 dig_calls=0 shovel=1', out)
        self.assertIn('PASS v148', out)


if __name__ == '__main__':
    unittest.main()
