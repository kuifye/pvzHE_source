"""v158：被魅惑巨人抛出的小鬼必须继承母体阵营。

用户 2026-11-09 报：「battle_damage.c 里巨人半血通过 spawn_imp() 生成小鬼，
但最终调的是 spawn_zombie(ztype_by_name("ZombieImp"), row, x)，
没有根据母体 z->hypno 设置阵营」，表现为「友方巨人扔出敌方小鬼」。

修法（不动投掷动画时机，那是 v152 文档里另立的下一步工程）：
  battle_damage.h  spawn_imp 回调加第三参数 hypno
  battle_damage.c  调用处传 z->hypno
  battle.c         damage_spawn_imp 改走 spawn_zombie_ex(..., hypno)
                   -> zombie_hypnotize()，与挑战关空投友军同一入口
  damage_probe.c   差分探针桩同步签名（check_damage_extraction.py 用 -Werror）

验证两层：真编译探针锁数据流与落地阵营；静态锁住源码锚点防止被改回去。
"""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT, native_include_flags, native_source

SRC = ROOT / 'native/src/battle'
DAMAGE_H = SRC / 'battle_damage.h'
DAMAGE_C = SRC / 'battle_damage.c'
BATTLE_C = SRC / 'battle.c'
DAMAGE_STUB = ROOT / 'tools/host_probe/damage_probe.c'


class ImpCampSource(unittest.TestCase):
    def test_callback_carries_hypno(self):
        h = DAMAGE_H.read_text(encoding='utf-8')
        self.assertIn('void (*spawn_imp)(int row, float x, int hypno);', h,
                      'spawn_imp 回调必须带阵营参数')
        self.assertNotIn('void (*spawn_imp)(int row, float x);', h)

    def test_damage_passes_mother_camp(self):
        c = DAMAGE_C.read_text(encoding='utf-8')
        self.assertIn('effects->spawn_imp(z->row, z->x - S(CELL_W), z->hypno);', c,
                      '半血阈值必须把母体 z->hypno 交给生成回调')
        # 不能退回不带阵营的调用
        self.assertNotIn('effects->spawn_imp(z->row, z->x - S(CELL_W));', c)

    def test_battle_lands_through_spawn_zombie_ex(self):
        b = BATTLE_C.read_text(encoding='utf-8')
        self.assertIn('static void damage_spawn_imp(int row, float x, int hypno)', b)
        self.assertIn('spawn_zombie_ex(ztype_by_name("ZombieImp"), row, x, hypno);', b,
                      '落地必须走带阵营的生成入口，不能直接 spawn_zombie')
        self.assertNotIn('spawn_zombie(ztype_by_name("ZombieImp"), row, x);', b)
        self.assertIn('static int spawn_zombie_ex(int type, int row, float x, int hypno);', b,
                      'damage_spawn_imp 在文件前部，需要前置声明')
        # spawn_zombie_ex 本体必须真的翻阵营
        start = b.find('static int spawn_zombie_ex(int type,int row,float x,int hypno) {')
        self.assertGreater(start, 0)
        body = b[start:b.find('\n}', start) + 2]
        self.assertIn('zombie_hypnotize(&g.zombies[slot])', body)

    def test_legacy_diff_stub_signature(self):
        """check_damage_extraction.py 用 -Werror 编译差分探针，桩签名必须同步。"""
        s = DAMAGE_STUB.read_text(encoding='utf-8')
        self.assertIn('static void spawn_imp(int row,float x,int hypno)', s)
        self.assertNotIn('static void spawn_imp(int row,float x) {', s)


class ImpCampProbe(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_probe(self):
        with tempfile.TemporaryDirectory(prefix='pvz-imp-camp-') as tmp:
            exe = Path(tmp) / 'imp-camp-probe'
            cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w',
                   '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                   *native_include_flags(ROOT),
                   '-I' + str(ROOT / 'native/src/audio'),
                   '-I' + str(ROOT / 'tools/host_probe/stub'),
                   str(ROOT / 'tools/host_probe/imp_camp_probe.c'),
                   str(native_source('battle_damage.c', ROOT)),
                   '-lm', '-o', str(exe)]
            subprocess.run(cmd, check=True, capture_output=True)
            out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
        self.assertIn('PASS v158 imp camp', out)


if __name__ == '__main__':
    unittest.main()
