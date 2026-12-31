"""v157/v160：诱惑菇的魅惑必须晚于首次有效啃食（先咬一口，再播放被魅惑效果）。

用户 2026-11-09 第一次报：「僵尸一旦接触目标，魅惑反应仍可能先于首次有效啃食
发生」。旧顺序 reaction -> 置 eating -> 推进 Eat 动画 -> 算伤害。
v157 把「被啃反制」按原作时序拆成两段：
  · zombie_try_plant_reaction()  接触即反应（大蒜），留在伤害前（独占本帧，
    自己结一口 GARLIC_BITE_DAMAGE，挪后会双结算）；
  · zombie_try_hypno_reaction()  啃食后反应（魅惑），放在 plant_apply_damage()
    之后。

用户 2026-11-09 第二次报：v157 的门控 `hurt > 0` 仍然不对。普通僵尸伤害是
连续 DPS（hurt = zdps(z) * dt），接触首帧就 > 0，所以还是「接触即魅惑」。
v160 改由 chomp_now（Eat 动画的咬合拍事件，与啃食音效同一时钟）触发。

验证两层：
  1) 真编译宿主探针：接触首帧必须还没魅惑，跑到咬合拍才魅惑；魅惑大蒜被
     魅惑前 hp 已下降；
  2) 静态锁住源码里三个锚点的先后顺序 + 魅惑门控不再是裸 hurt > 0。
"""
import os
import shutil
import subprocess
import tempfile
import unittest

from pvztool.paths import ROOT, native_include_flags, native_source

ZOMBIES = ROOT / 'native/src/battle/battle_zombies.c'


class HypnoBiteOrderSource(unittest.TestCase):
    def test_call_order_in_source(self):
        s = ZOMBIES.read_text(encoding='utf-8')
        # 只看 zombie_update_one() 的 target 分支：三个锚点必须依次出现
        i_garlic = s.find('if (!hypno_pending && zombie_try_plant_reaction')
        i_damage = s.find('plant_apply_damage(ctx->world, target, hurt')
        i_hypno = s.find('zombie_try_hypno_reaction(ctx, z, target)) return 0')
        self.assertGreater(i_garlic, 0, '缺少接触即反应调用点')
        self.assertGreater(i_damage, 0, '缺少常规啃食伤害结算')
        self.assertGreater(i_hypno, 0, '缺少啃食后魅惑调用点')
        self.assertLess(i_garlic, i_damage, '大蒜反应必须仍在伤害之前')
        self.assertLess(i_damage, i_hypno, '魅惑必须晚于首次有效啃食')

    def test_reaction_split(self):
        s = ZOMBIES.read_text(encoding='utf-8')
        self.assertIn('static int zombie_try_hypno_reaction(', s)
        # 拆分后，接触即反应函数里不能再直接魅惑
        body = s[s.find('static int zombie_try_plant_reaction('):
                 s.find('static int zombie_try_hypno_reaction(')]
        self.assertNotIn('zombie_hypnotize', body)
        self.assertIn('GARLIC_BITE_DAMAGE', body)
        # 睡眠判断（v145）必须留在魅惑函数里
        hypno_body = s[s.find('static int zombie_try_hypno_reaction('):
                       s.find('static int zombie_try_garlic(')]
        self.assertIn('!target->asleep && pb_is_hypno(target->type)', hypno_body)
        self.assertIn('zombie_hypnotize(z)', hypno_body)

    def test_hypno_gate_is_chomp_event(self):
        """v160：门控必须是咬合拍事件，不能退回裸 `hurt > 0`。

        裸 `hypno_pending && hurt > 0.0f` 在连续 DPS 下接触首帧就成立 ——
        这正是用户两轮都报到的「一口没咬就魅惑」。
        """
        s = ZOMBIES.read_text(encoding='utf-8')
        self.assertIn('static int zombie_eat_sfx(Zombie *z)', s)
        self.assertIn('int chomp = (phase < z->chomp_phase) ? 1 : 0;', s)
        self.assertIn('return chomp;', s)
        # 咬合拍只在啃食（非砸击）分支取样
        self.assertIn('int chomp_now = 0;', s)
        self.assertIn('chomp_now = zombie_eat_sfx(z);', s)
        self.assertIn('hypno_pending && chomp_now && hurt > 0.0f', s)
        # 不允许残留旧的裸门控写法
        self.assertNotIn('hypno_pending && hurt > 0.0f', s)
        # 砸击型没有 Eat 动画，不得从 Smash 分支取咬合拍
        smash_i = s.find('if (zombie_smash_damage(z) > 0.0f) {')
        chomp_i = s.find('chomp_now = zombie_eat_sfx(z);')
        self.assertGreater(chomp_i, smash_i, '咬合拍取样必须在非砸击分支')


class HypnoBiteOrderProbe(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_probe(self):
        modules = ['battle_zombies.c', 'battle_damage.c', 'battle_plants.c', 'plant_visual_action.c',
                   'battle_world.c', 'battle_common.c', 'battle_entities.c',
                   'battle_projectiles.c', 'battle_collision.c', 'battle_projectile_policy.c',
                   'battle_map.c', 'plant_behavior.c', 'animation_clip.c']
        with tempfile.TemporaryDirectory(prefix='pvz-hypno-order-') as tmp:
            exe = os.path.join(tmp, 'hypno-order-probe')
            cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w',
                   '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                   *native_include_flags(ROOT),
                   '-I' + str(ROOT / 'native/src/audio'),
                   '-I' + str(ROOT / 'tools/host_probe/stub'),
                   str(ROOT / 'tools/host_probe/hypno_bite_order_probe.c'),
                   *[str(native_source(module, ROOT)) for module in modules],
                   '-lm', '-o', exe]
            subprocess.run(cmd, check=True, capture_output=True)
            out = subprocess.run([exe], check=True, capture_output=True, text=True).stdout

        # v160 核心：接触首帧不许魅惑，第一次咬合拍才魅惑
        self.assertIn('touch_frame_hypno=0', out)
        self.assertIn('case1 shroom hypno=1 plant_used=0 touch_frame_hypno=0', out)
        self.assertIn('case2 second_zombie hypno=0', out)
        # 核心：魅惑大蒜被魅惑同一帧 hp 已下降
        self.assertIn('bite_landed_first=1', out)
        self.assertIn('case4 asleep hypno=0 plant_used=1', out)
        self.assertIn('case5 lethal_bite hypno=1 plant_used=0', out)
        self.assertIn('case6 garg hypno=1 plant_used=0 type_changed=1', out)
        self.assertIn('PASS v160 hypno waits for the Eat chomp event', out)


if __name__ == '__main__':
    unittest.main()
