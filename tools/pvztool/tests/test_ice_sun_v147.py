"""v147：寒光菇（PlantIceSunShroom）冰冻时按「每只被冻住的僵尸」产阳光。

用户 2026-11-09 问：「寒光菇现在冻结僵尸能正确给阳光了吗？」
改之前是 0 —— 它和冰菇王共用 comp_freezer_try 的收尾，只做
cold_effect_all()（冰冻 3s + 20 伤害）就销毁，场景里的 eventList 没接。

口径来自 pck 场景资源（TowerDefensePlantIceSunShroom.scn）：
  TowerDefenseCharacterEventSunCreate { num=15, mustForzen=true, byCamp=true }
CreateColdEffect 对每个敌方目标依次执行 [Forzen, Hurt(20), SunCreate]，
mustForzen 检查刚挂上的 Frozen：气球免疫冰冻 -> 不给阳光。

探针锁三件事：
  · 寒光菇：3 只普通僵尸被冻住 -> 3 颗 x 15 = 45；同屏气球 0 颗；
  · 冰菇王：同样冻 3 只 -> 0 颗（eventList 为空，别被共用函数带跑）；
  · 雪花寒冰菇：走 SNOWRAIN 收尾，同样 0 颗。
"""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT, native_include_flags, native_source

BEHAVIOR = ROOT / 'native/src/gameplay/plant_behavior.c'
PLANTS = ROOT / 'native/src/battle/battle_plants.c'

MODULES = ['battle_zombies.c', 'battle_damage.c', 'battle_plants.c',
           'battle_plant_life.c', 'plant_visual_action.c',
           'battle_world.c', 'battle_common.c', 'battle_entities.c',
           'battle_projectiles.c', 'battle_collision.c', 'battle_projectile_policy.c',
           'battle_map.c', 'plant_behavior.c', 'animation_clip.c']


class IceSunSource(unittest.TestCase):
    def test_freezer_sun_value_from_scene(self):
        s = BEHAVIOR.read_text(encoding='utf-8')
        body = s[s.find('int pb_freeze_sun(int type)'):]
        body = body[:body.find('\n}')]
        # 寒光菇与寒光土豆雷的场景 eventList 完全一致（num=15/mustForzen/byCamp）
        self.assertIn('PlantIceSunShroom', body)
        self.assertIn('PlantIceSunMine', body)
        self.assertEqual(body.count('return 15;'), 2,
                         '两株共用同一份 eventList；num=15 不能改成别的值')

    def test_cold_effect_keeps_frozen_gate(self):
        s = PLANTS.read_text(encoding='utf-8')
        i = s.find('static void cold_effect_all_ex(')
        self.assertGreater(i, 0, '缺少 cold_effect_all_ex')
        body = s[i:i + 2000]
        self.assertIn('int frozen = !z->air;', body)
        self.assertIn('if (frozen && sun_each > 0)', body,
                      '气球没冻上就不该掉阳光（mustForzen）')
        # 先冻再扣血再掉阳光，顺序与原作 [Forzen, Hurt, SunCreate] 一致
        self.assertLess(body.index('z->freeze = 3.0f'), body.index('damage_zombie(z, 20.0f)'))
        self.assertLess(body.index('damage_zombie(z, 20.0f)'), body.index('sun_each > 0'))
        # 死亡演出中的不再吃冰冻/伤害（GetCampTarget 的 !die && !nearDie）
        self.assertIn('!z->used || z->dying || z->hypno', body)
        # 两处调用：冰冻系收尾 + 寒光土豆雷引爆
        self.assertEqual(s.count('cold_effect_all_ex(ctx, pb_freeze_sun(p->type));'), 2,
                         '寒光土豆雷引爆时也要走一次全屏冰冻')


class IceSunProbe(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_probe(self):
        with tempfile.TemporaryDirectory(prefix='pvz-ice-sun-') as tmp:
            exe = Path(tmp) / 'ice-sun-probe'
            cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w',
                   '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                   *native_include_flags(ROOT),
                   '-I' + str(ROOT / 'native/src/audio'),
                   '-I' + str(ROOT / 'tools/host_probe/stub'),
                   str(ROOT / 'tools/host_probe/ice_sun_probe.c'),
                   *[str(native_source(m, ROOT)) for m in MODULES],
                   '-lm', '-o', str(exe)]
            subprocess.run(cmd, check=True, capture_output=True)
            out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
        self.assertIn('icesun   plant_used=0 frozen=3 balloon_freeze=0.0 suns=3 total=45', out)
        self.assertIn('iceking  plant_used=0 frozen=3 balloon_freeze=0.0 suns=0 total=0', out)
        # 寒光土豆雷：全屏冻 3 只 + 3x15 + 自身两颗 50；气球不给、被炸死的触发者不给
        self.assertIn('icesunmine plant_used=0 frozen=3 balloon_freeze=0.0 suns=5 total=145', out)
        self.assertIn('PASS v147', out)


if __name__ == '__main__':
    unittest.main()
