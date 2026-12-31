"""v304 咖啡伞补进「保护伞」名单（维护者 2026-11-15 07:39：
「咖啡伞、叶子高坚果、坚果保护伞，机制都接上了吗？可以挡蹦极」）

原作依据（resources/pvz_src/）：
  TowerDefensePlantCoffeeleaf.cs:52/:57  -> 取 BlockComponent，SetCheckRectangleSize(grid*4)
  TowerDefensePlantNutleaf.cs:52/:57     -> 同上，且 .res 显式 blockType=["General","Jump"]
  TowerDefensePlantTallnutUmbrella.cs:57 -> grid*3.5
  BlockComponent.cs:215 BlockCheckCharacter -> 命中后 character.Block(parent) + OnBlock
  TowerDefenseZombieBungi.cs:691 CanBlock -> canBlock && z <= 50（快落地才可被挡）
  TowerDefenseZombieBungi.cs:560 RiseEntered -> 被挡后 rise 时长 1.5s 缩到 0.75s

移植版没有 BlockComponent 这层实体，用 battle_umbrella.h 的名字白名单等价：
`battle_umbrella_cover()` 既是蹦极的落地判定（battle_zombies.c::bungi_umbrella_blocks），
也是抛射弹落地与 BOSS 导弹的挡板（battle.c:1847 / 1949）。名单漏登记 = 该株三样全失效。

本测试是静态锁 + Python 复算，不依赖 C 编译器（真编译走编译机）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
UMBRELLA_H = ROOT / 'native/src/battle/battle_umbrella.h'
ZOMBIES_C = ROOT / 'native/src/battle/battle_zombies.c'
BATTLE_C = ROOT / 'native/src/battle/battle.c'
TD_PLANT = ROOT / 'native/src/orig/td_plant.h'

UH = UMBRELLA_H.read_text(encoding='utf-8')
ZC = ZOMBIES_C.read_text(encoding='utf-8')
BC = BATTLE_C.read_text(encoding='utf-8')
P = TD_PLANT.read_text(encoding='utf-8')


def fn(src, sig):
    i = src.index(sig)
    j = src.index('\n}', i)
    return src[i:j + 2]


def umbrella_names():
    body = fn(UH, 'static inline int battle_umbrella_name(')
    m = re.search(r'names\[\]\s*=\s*\{([^}]*)\}', body)
    return re.findall(r'"([^"]+)"', m.group(1))


class TestUmbrellaRoster(unittest.TestCase):
    def test_three_plants_asked_by_owner(self):
        """维护者点名的三株都必须能挡。"""
        names = umbrella_names()
        for n in ('PlantCoffeeleaf', 'PlantNutleaf', 'PlantTallnutUmbrella'):
            self.assertIn(n, names, f'{n} 必须在保护伞白名单里')

    def test_existing_umbrellas_kept(self):
        names = umbrella_names()
        for n in ('PlantUmbrellaleaf', 'PlantStarleaf', 'PlantSealeaf', 'PlantUmbrellaTorch'):
            self.assertIn(n, names, f'{n} 不能被挤掉')

    def test_roster_is_exactly_seven(self):
        self.assertEqual(len(umbrella_names()), 7)

    def test_no_false_positives(self):
        """荷叶伞是水上载体、咖啡豆是唤醒道具，都不是阻挡伞。"""
        names = umbrella_names()
        for n in ('PlantLilyLeaf', 'PlantCoffeebean', 'PlantCoffeebeanSale', 'PlantMoonGodBean'):
            self.assertNotIn(n, names, f'{n} 不该进阻挡名单')

    def test_coffeeleaf_has_block_component_in_source(self):
        """反编译依据：咖啡伞确实挂 BlockComponent，不是我们凭空加的。"""
        src = (ROOT / 'resources/pvz_src/TowerDefensePlantCoffeeleaf.cs').read_text(encoding='utf-8')
        self.assertIn('GetRuntime<BlockComponent>()', src)
        self.assertIn('SetCheckRectangleSize(TowerDefenseManager.Instance.GetMapGridSize() * 4f)', src)


class TestCoverWindow(unittest.TestCase):
    def body(self):
        return fn(UH, 'static inline Plant *battle_umbrella_cover(')

    def test_three_by_three(self):
        b = self.body()
        self.assertIn('r=row-1;r<=row+1', b)
        self.assertIn('c=col-1;c<=col+1', b)

    def test_bounds_guarded(self):
        b = self.body()
        self.assertIn('row<0 || row>=ROWS || col<0 || col>=COLS', b)
        self.assertIn('r<0 || r>=ROWS || c<0 || c>=COLS', b)

    def test_dead_and_sleeping_plants_do_not_cover(self):
        b = self.body()
        self.assertIn('!p->used', b)
        self.assertIn('p->hp<=0', b)
        self.assertIn('p->asleep', b)
        self.assertIn('p->hypno_sleep', b)

    def test_all_slots_scanned(self):
        self.assertIn('sl<TD_SLOT_COUNT', self.body())

    def test_python_recount_of_window(self):
        """复算：半径 1 的方框，中心格 + 8 邻格 = 9 格。"""
        def hit(row, col, r, c):
            if not (0 <= r < 5 and 0 <= c < 9):
                return False
            return abs(r - row) <= 1 and abs(c - col) <= 1
        self.assertEqual(sum(hit(2, 4, r, c) for r in range(5) for c in range(9)), 9)
        self.assertTrue(hit(2, 4, 1, 3))
        self.assertFalse(hit(2, 4, 0, 4))
        self.assertFalse(hit(0, 0, 1, 1) is False)  # 角格也能覆盖到


class TestBungeeHook(unittest.TestCase):
    def test_bungee_uses_cover(self):
        body = fn(ZC, 'static int bungi_umbrella_blocks(')
        self.assertIn('battle_umbrella_cover(ctx->world, z->bungi_row, z->bungi_col)', body)

    def test_blocked_at_landing_only(self):
        """被弹开只发生在落地那一帧（原作 CanBlock 要求 z<=50，
        对应移植版 Drop 段 t>=1.0 落地）；空中不判定。"""
        body = fn(ZC, 'static int zombie_try_bungee(')
        self.assertIn('if (bungi_umbrella_blocks(ctx, z))', body)
        seg = body[body.index('if (bungi_umbrella_blocks(ctx, z))'):]
        self.assertIn('z->bungi_state = 3;', seg[:200], '被挡 -> 直接进 Rise 升回去')

    def test_blocked_bungee_does_not_steal(self):
        """被挡那一支不能落到 bungi_steal_plants()。"""
        body = fn(ZC, 'static int zombie_try_bungee(')
        blocked = body.index('if (bungi_umbrella_blocks(ctx, z))')
        steal = body.index('bungi_steal_plants(ctx, z)')
        self.assertLess(blocked, steal)


class TestSharedBlockers(unittest.TestCase):
    """名单同时管抛射弹与 BOSS 导弹 —— 咖啡伞一起挡，与原作同一个组件一致。"""

    def test_lob_projectile_blocked(self):
        # v305 起不再只判 NULL：先取到那一株伞的指针，再给它挂 Block 动作。
        self.assertIn('Plant *umb=battle_umbrella_cover(w,row,col);', BC)
        self.assertIn('if(umb){battle_umbrella_block_anim(umb);b->used=0;', BC)

    def test_boss_missile_blocked(self):
        seg = BC[BC.index('boss_dave_missile'):]
        self.assertIn('battle_umbrella_cover(w,row,col)', seg[:2000])

    def test_call_sites_count(self):
        self.assertEqual(BC.count('battle_umbrella_cover('), 2,
                         'battle.c 里正好两处：BOSS 导弹 + 抛射弹落地')


class TestVersionMarker(unittest.TestCase):
    def test_v304_comment_present(self):
        self.assertIn('v304', UH)

    def test_data_rows_untouched(self):
        """只补名单，三株的数值一个没动。"""
        rows = {n: [l for l in P.splitlines() if f'"{n}"' in l][0]
                for n in ('PlantCoffeeleaf', 'PlantNutleaf', 'PlantTallnutUmbrella')}
        self.assertIn('"咖啡伞", 150, 7.5f, 300.0f', rows['PlantCoffeeleaf'])
        self.assertIn('"坚果保护伞", 150, 30.0f, 4000.0f', rows['PlantNutleaf'])
        self.assertIn('"叶子高坚果", 150, 30.0f, 8000.0f', rows['PlantTallnutUmbrella'])


if __name__ == '__main__':
    unittest.main(verbosity=2)
