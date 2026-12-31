"""gen_plants_anim.py 的非破坏性契约。

背景
----
正式源（native/assets/game/plants_anim）有 338 个角色目录，而 `work/` 侧只有 179 个
角色的来源 —— 另外 159 个只活在正式源里。旧版脚本是「先 rmtree 整个输出目录、
再按 plan 重建」，一跑就把那 159 个删掉，对应植物立刻退回灰块（v123 §34.7 的坑）。
2026-11-07 04:0x 改成增量：计划外的目录原样保留、与源内容不同的角色默认保留正式源
（有 31 个角色的页比 work/gen-fire|gen-idle 更新，覆盖等于静默降级）。
这里把那三条钉住，避免有人为了「干净重建」把它改回去。
"""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT

SCRIPT = ROOT / 'tools' / 'gen_plants_anim.py'
SRC = SCRIPT.read_text(encoding='utf-8')


class PipelineSafety(unittest.TestCase):

    def test_no_wholesale_rmtree_of_output(self):
        self.assertNotIn('rmtree(args.out)', SRC,
                         '整目录清空又回来了：会删掉 159 个没有任何 work 来源的角色')

    def test_prune_and_force_are_explicit(self):
        self.assertIn("add_argument('--prune'", SRC)
        self.assertIn("add_argument('--force'", SRC)

    def test_dry_run_reports_unknown_characters_as_kept(self):
        """正式源里计划外的目录必须被识别为「保留」，且 dry-run 不动磁盘。"""
        with tempfile.TemporaryDirectory() as tmp:
            tree = Path(tmp) / 'tree'
            fake = tree / 'PlantThatOnlyExistsHere'
            fake.mkdir(parents=True)
            page = fake / 'Idle__part000.png'
            page.write_bytes(b'\x89PNG\r\n\x1a\n')
            r = subprocess.run([sys.executable, str(SCRIPT), '--out', str(tree),
                                '--report', str(Path(tmp) / 'r.json'), '--dry-run'],
                               capture_output=True, text=True, timeout=600,
                               cwd=str(ROOT), env={'PYTHONPATH': str(ROOT / 'tools'),
                                                   'PATH': '/usr/bin:/bin:/usr/local/bin'})
            self.assertEqual(r.returncode, 0, r.stderr[-2000:])
            self.assertIn('计划外角色 1 个', r.stdout)
            self.assertTrue(page.is_file(), 'dry-run 不该删文件')
            self.assertIn('计划内角色', r.stdout, '缺少「一致/不一致」统计，无法判断降级风险')

    def test_real_run_never_deletes_orphan(self):
        """没有来源登记的孤儿目录，即使真跑（不加 --prune）也必须留着。"""
        with tempfile.TemporaryDirectory() as tmp:
            tree = Path(tmp) / 'tree'
            fake = tree / 'PlantThatOnlyExistsHere'
            fake.mkdir(parents=True)
            page = fake / 'Idle__part000.png'
            page.write_bytes(b'\x89PNG\r\n\x1a\n')
            r = subprocess.run([sys.executable, str(SCRIPT), '--out', str(tree),
                                '--report', str(Path(tmp) / 'r.json')],
                               capture_output=True, text=True, timeout=900,
                               cwd=str(ROOT), env={'PYTHONPATH': str(ROOT / 'tools'),
                                                   'PATH': '/usr/bin:/bin:/usr/local/bin'})
            self.assertEqual(r.returncode, 0, r.stderr[-2000:])
            self.assertTrue(page.is_file(), '真跑把孤儿目录删了')
            self.assertTrue((Path(tmp) / 'plants_anim.lock.json').is_file(),
                            '没有写锁文件，下次无法对账')

    def test_sources_come_from_registry_not_hardcoded(self):
        """来源必须走 tools/plants_anim_sources.json，别再在脚本里堆路径和角色白名单。"""
        self.assertIn('plants_anim_sources.json', SRC)
        self.assertNotIn("ROOT / 'work/gen-fire/plants_anim'", SRC,
                         '路径又写回脚本里了：新增批次会漏登记')
        self.assertNotIn('"PumpkinFireIce", "PumpkinSun", "CatPumpkin"', SRC,
                         '53 个角色的优先名单应该放在登记表的 prefer 字段')

    def test_prune_only_touches_restorable_characters(self):
        self.assertIn('prunable', SRC)
        self.assertIn('illegal', SRC, '缺少「丢了非显式删除的目录就 exit 2」的不变量')


class BatchMergeDryRun(unittest.TestCase):
    """apply_plant_batch 的 dry-run 不许写盘（2026-11-07 踩过：dry-run 直接换页）。"""

    def test_dry_run_does_not_touch_headers_or_pages(self):
        script = ROOT / 'tools' / 'pvztool' / 'animation' / 'apply_plant_batch.py'
        idle_bake = ROOT / 'work/c36-idle-scale1'
        if not (idle_bake / 'catalog.json').is_file():
            self.skipTest('缺少 C36 烘焙产物（work/ 被清理）')
        with tempfile.TemporaryDirectory() as tmp:
            idle_h = Path(tmp) / 'idle.h'
            action_h = Path(tmp) / 'action.h'
            idle_h.write_text((ROOT / 'native/src/animation/plant_idle_catalog.h').read_text(encoding='utf-8'),
                              encoding='utf-8')
            action_h.write_text((ROOT / 'native/src/animation/plant_action_catalog.h').read_text(encoding='utf-8'),
                                encoding='utf-8')
            before = (idle_h.read_bytes(), action_h.read_bytes())
            r = subprocess.run([sys.executable, '-m', 'pvztool.animation.apply_plant_batch',
                                '--idle-bake', 'work/c36-idle-scale1',
                                '--attack-bake', 'work/c36-attack-scale1',
                                '--skip-pages', '--dry-run',
                                '--idle-header', str(idle_h),
                                '--action-header', str(action_h)],
                               capture_output=True, text=True, timeout=900,
                               cwd=str(ROOT), env={'PYTHONPATH': str(ROOT / 'tools'),
                                                   'PATH': '/usr/bin:/bin:/usr/local/bin'})
            self.assertEqual(r.returncode, 0, r.stderr[-2000:])
            self.assertEqual(before, (idle_h.read_bytes(), action_h.read_bytes()),
                             'dry-run 改了目录表')


if __name__ == '__main__':
    unittest.main()
