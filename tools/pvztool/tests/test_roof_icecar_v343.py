# -*- coding: utf-8 -*-
"""v343 屋顶关冰车 -> 篮球车（ZombieCatapult）。

维护者口径（2026-12-13）：
  「把屋顶关所有的冰车都替换成篮球车」→ 确认：篮球车 = 投石车
  ZombieCatapult（图鉴「投掷篮球攻击植物，最多 20 枚」），范围按地图走
  （Roof / RoofNight 的所有关卡，含挑战关与小游戏里的屋顶图）。

实现口径：
  · 不改 td_levels_data.h（生成表，勿手改），走 level_wave_manager() 的
    运行期覆盖（v212 起的手法）；
  · 只换名字，波数 / 每波只数 / 旗帜节奏 / dynamicPlantfood / 波号索引全部
    保持原值 —— 挑战关与小游戏的事件出怪按波号查表，不能被错位；
  · 冰车全家前缀匹配 ZombieZamboni*，不写死两个名字；
  · 非屋顶图（含戴夫后院的 DaveHighland*）零命中，Ch3/Ch4/Ch8/Ch9 的冰车
    必须原样保留。
"""

import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BATTLE = ROOT / "native" / "src" / "battle"
SRC = ROOT / "native" / "src"
ROOF_H = BATTLE / "battle_roof_swap.h"
WAVE_C = BATTLE / "battle_wave.c"
LEVELS = SRC / "orig" / "td_levels_data.h"
ORDER = SRC / "orig" / "td_level_order.h"
APP_C = SRC / "app.c"


def read(p):
    return p.read_text(encoding="utf-8")


PROBE = r"""
#include <stdio.h>
#include <string.h>
#include "battle_roof_swap.h"

static int fails = 0;
static void chk(const char *tag, int ok) {
    printf("%-56s %s\n", tag, ok ? "ok" : "FAIL");
    if (!ok) fails++;
}

static TowerDefenseLevelSpawnConfig sp[8];
static TowerDefenseLevelWaveConfig wv[4];
/* 真实工程里「一关一个静态关卡对象 + 一个静态波表对象」，缓存键是
 * (lv, src) 这一对指针。探针里每造一套就用新的一对，不能复用地址，
 * 否则第二次 setup 会命中上一次的缓存（那样测不出名字改写）。 */
static TowerDefenseLevelConfig lv_pool[16];
static TowerDefenseLevelWaveManagerConfig wm_pool[16];
static int pool_slot;
static TowerDefenseLevelConfig *lv;
static TowerDefenseLevelWaveManagerConfig *wm;

/* 造一个 1 波（或 2 波）的迷你波表。b 组只在 two_waves=1 时启用。 */
static void setup(const char *map, const char * const *names, const int *nums, int nsp,
                  int two_waves) {
    if (pool_slot >= 16) pool_slot = 0;
    lv = &lv_pool[pool_slot];
    wm = &wm_pool[pool_slot];
    ++pool_slot;
    memset(sp, 0, sizeof(sp));
    for (int i = 0; i < nsp; ++i) {
        sp[i].zombie = names[i];
        sp[i].line = -1;
        sp[i].num = nums[i];
    }
    memset(wv, 0, sizeof(wv));
    wv[0].spawn = sp;
    wv[0].spawnCount = nsp;
    wv[0].dynamicPlantfood = 0;
    if (two_waves) {
        wv[1] = wv[0];
        wv[1].spawn = sp;      /* 第二波同内容，只为验证多波都过一遍 */
        wv[1].spawnCount = nsp;
    }
    memset(wm, 0, sizeof(*wm));
    wm->flagZombie = "ZombieFlag";
    wm->flagWaveInterval = 7.0f;
    wm->wave = wv;
    wm->waveCount = two_waves ? 2 : 1;
    memset(lv, 0, sizeof(*lv));
    lv->name = "Level5_8";
    lv->map = map;
}

static int is_cat(const TowerDefenseLevelSpawnConfig *s) {
    return s->zombie && !strcmp(s->zombie, "ZombieCatapult");
}

int main(void) {
    /* ---- A. Roof：普通冰车 + 普通僵尸混排 ---- */
    {
        static const char *nm[] = { "ZombieZamboni", "ZombieNormal", "ZombieZamboni" };
        static const int num[] = { 1, 3, 2 };
        setup("Roof", nm, num, 3, 0);
        const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, wm);
        chk("Roof: swapped (not original pointer)", r != wm);
        chk("Roof: waveCount kept", r && r->waveCount == wm->waveCount);
        chk("Roof: spawnCount kept", r && r->wave[0].spawnCount == 3);
        chk("Roof: zamboni#0 -> catapult", r && is_cat(&r->wave[0].spawn[0]));
        chk("Roof: zamboni#2 -> catapult", r && is_cat(&r->wave[0].spawn[2]));
        chk("Roof: normal untouched", r && !strcmp(r->wave[0].spawn[1].zombie, "ZombieNormal"));
        chk("Roof: num kept 1/3/2",
            r && r->wave[0].spawn[0].num == 1 && r->wave[0].spawn[1].num == 3 &&
            r->wave[0].spawn[2].num == 2);
        chk("Roof: source table untouched", !strcmp(wm->wave[0].spawn[0].zombie, "ZombieZamboni"));
        const TowerDefenseLevelWaveManagerConfig *r2 = roof_icecar_swap(lv, wm);
        chk("Roof: cache idempotent", r2 == r);
    }

    /* ---- B. RoofNight：投冰车 ---- */
    {
        static const char *nm[] = { "ZombieZambonipult", "ZombieSleeper" };
        static const int num[] = { 2, 4 };
        setup("RoofNight", nm, num, 2, 0);
        const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, wm);
        chk("RoofNight: zambonipult -> catapult", r && is_cat(&r->wave[0].spawn[0]));
        chk("RoofNight: sleeper untouched", r && !strcmp(r->wave[0].spawn[1].zombie, "ZombieSleeper"));
    }

    /* ---- C. 冰车全家按前缀覆盖（机枪 / 寒冰菇） ---- */
    {
        static const char *nm[] = { "ZombieZamboniGatlingPea", "ZombieZamboniIceShroom" };
        static const int num[] = { 1, 1 };
        setup("RoofNight", nm, num, 2, 0);
        const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, wm);
        chk("RoofNight: gatling ice car -> catapult", r && is_cat(&r->wave[0].spawn[0]));
        chk("RoofNight: iceshroom ice car -> catapult", r && is_cat(&r->wave[0].spawn[1]));
    }

    /* ---- D. 多波：每一波都过一遍 ---- */
    {
        static const char *nm[] = { "ZombieZamboni" };
        static const int num[] = { 3 };
        setup("Roof", nm, num, 1, 1);
        const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, wm);
        chk("2 waves: wave0 swapped", r && is_cat(&r->wave[0].spawn[0]));
        chk("2 waves: wave1 swapped", r && is_cat(&r->wave[1].spawn[0]));
    }

    /* ---- E. 非屋顶图：必须原样返回（第三章后院冰车不能被误伤） ---- */
    {
        static const char *nm[] = { "ZombieZamboni" };
        static const int num[] = { 2 };
        const char *maps[] = { "Frontlawn", "Backyard", "BackyardNight",
                               "DaveHighlandDay", "DaveHighlandNight",
                               "UndeadVillageEmpty", "LaboratoryAlert",
                               "FrontlawnThreePart", "FogBackyardNight" };
        for (unsigned i = 0; i < sizeof(maps) / sizeof(maps[0]); ++i) {
            char tag[64];
            setup(maps[i], nm, num, 1, 0);
            const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, wm);
            snprintf(tag, sizeof(tag), "non-roof %s: untouched", maps[i]);
            chk(tag, r == wm);
        }
    }

    /* ---- F. 屋顶图但没有冰车：原样返回，零拷贝 ---- */
    {
        static const char *nm[] = { "ZombieNormal", "ZombieBungi" };
        static const int num[] = { 3, 1 };
        setup("Roof", nm, num, 2, 0);
        const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, wm);
        chk("Roof without ice car: untouched", r == wm);
        /* 紧接着切到有冰车的屋顶关：缓存必须重建，不能吐出上一关的空结果 */
        static const char *nm2[] = { "ZombieZamboni" };
        static const int num2[] = { 1 };
        setup("Roof", nm2, num2, 1, 0);
        const TowerDefenseLevelWaveManagerConfig *r3 = roof_icecar_swap(lv, wm);
        chk("Roof then ice car: rebuilt", r3 != wm && is_cat(&r3->wave[0].spawn[0]));
    }

    /* ---- G. 越界保护：波数超额时回落原表 ---- */
    {
        static const char *nm[] = { "ZombieZamboni" };
        static const int num[] = { 1 };
        setup("Roof", nm, num, 1, 0);
        wm->waveCount = ROOF_SWAP_MAX_WAVES + 1;   /* 只有 1 项 wave，故意越界 */
        const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, wm);
        chk("over max waves: fallback to source", r == wm);
    }

    /* ---- H. 空表 / 空指针 ---- */
    chk("null lv: untouched", roof_icecar_swap(NULL, wm) == wm);
    chk("null src: returns null", roof_icecar_swap(lv, NULL) == NULL);
    {
        static const char *nm[] = { "ZombieZamboni" };
        static const int num[] = { 1 };
        setup("Roof", nm, num, 1, 0);
        wm->waveCount = 0;
        chk("zero waves: untouched", roof_icecar_swap(lv, wm) == wm);
        wm->wave = NULL;
        wm->waveCount = 1;
        chk("null wave: untouched", roof_icecar_swap(lv, wm) == wm);
    }

    if (fails) printf("FAILS=%d\n", fails);
    return fails ? 1 : 0;
}
"""


class TestRoofSwapSource(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.h = read(ROOF_H)
        cls.w = read(WAVE_C)

    def test_header_exists(self):
        self.assertTrue(ROOF_H.exists())

    def test_map_judge(self):
        self.assertIn('!strcmp(lv->map, "Roof")', self.h)
        self.assertIn('!strcmp(lv->map, "RoofNight")', self.h)
        # 精确比较，不能用 strstr —— 否则以后加个 "RoofTop" 之类会被吞进来
        self.assertNotIn('strstr(lv->map', self.h)

    def test_ice_car_family_prefix(self):
        self.assertIn('strncmp(nm, "ZombieZamboni", 13)', self.h)

    def test_target_is_catapult(self):
        self.assertIn('g_roof_swap_spawn[i][k].zombie = "ZombieCatapult";', self.h)

    def test_only_renames(self):
        """只换名字：不能动 num / spawnCount / waveCount / flagWaveInterval。"""
        self.assertIn("g_roof_swap_wave[i] = *w;", self.h)
        self.assertIn("g_roof_swap_spawn[i][k] = w->spawn[k];", self.h)
        self.assertNotIn(".num =", self.h)
        self.assertNotIn("spawnCount =", self.h)
        self.assertNotIn("flagWaveInterval =", self.h)

    def test_wave_manager_wraps_everything(self):
        """包装必须在最外层：单行调用 base，所有分支都过一遍。"""
        self.assertIn("static const TowerDefenseLevelWaveManagerConfig *level_wave_manager_base(",
                      self.w)
        self.assertIn("return roof_icecar_swap(lv, level_wave_manager_base(lv));", self.w)
        # 包装函数体内不许再有分支（有分支就会漏掉某条返回路径）
        body = self.w.split("const TowerDefenseLevelWaveManagerConfig *level_wave_manager(", 1)[1]
        body = body.split("\n}", 1)[0]
        self.assertNotIn("if (", body)

    def test_include_present(self):
        self.assertIn('#include "battle_roof_swap.h"', self.w)

    def test_hud_and_preview_use_manager(self):
        """入场预览与 HUD 必须仍走 level_wave_manager，换表后画面一致。"""
        self.assertIn("level_wave_manager(", read(BATTLE / "battle_render.c"))
        self.assertIn("level_wave_manager(", read(BATTLE / "battle_entry_preview.c"))


class TestRoofLevelData(unittest.TestCase):
    """原始关卡表不许被手改 —— 替换只发生在运行期。"""

    @classmethod
    def setUpClass(cls):
        cls.text = read(LEVELS)
        cls.order = read(ORDER)
        cls.app = read(APP_C)

    def _roof_ice_counts(self):
        cur = mapn = None
        counts = {}
        for line in self.text.splitlines():
            m = re.match(r"/\* ---- (Ch\d+ \w+).*Map=(\w+)", line)
            if m:
                cur, mapn = m.group(1), m.group(2)
                continue
            if mapn not in ("Roof", "RoofNight"):
                continue
            for nm in ("ZombieZamboni", "ZombieZambonipult"):
                if '"%s"' % nm in line:
                    m2 = re.search(r"\"%s\", -?\d+, (\d+)" % nm, line)
                    if m2:
                        counts.setdefault(cur, {})
                        counts[cur][nm] = counts[cur].get(nm, 0) + int(m2.group(1))
        return counts

    def test_source_table_still_has_ice_cars(self):
        """源表里冰车还在（说明没人手改表），替换是运行期发生的。"""
        counts = self._roof_ice_counts()
        self.assertEqual(counts.get("Ch5 Level5_8", {}).get("ZombieZamboni"), 11)
        self.assertEqual(counts.get("Ch5 Level5_9", {}).get("ZombieZamboni"), 23)
        self.assertEqual(counts.get("Ch6 Level6_6", {}).get("ZombieZambonipult"), 8)
        self.assertEqual(counts.get("Ch6 Level6_7", {}).get("ZombieZambonipult"), 7)
        self.assertEqual(counts.get("Ch6 Level6_9", {}).get("ZombieZambonipult"), 15)

    def test_roof_levels_are_level5_1_10_and_level6_1_10(self):
        self.assertIn('"Level5_8"', self.order)
        self.assertIn('"Level5_9"', self.order)
        self.assertIn('"Level6_6"', self.order)
        self.assertIn('"Level6_7"', self.order)
        self.assertIn('"Level6_9"', self.order)

    def test_dave_chapters_rewrite_map_away_from_roof(self):
        """戴夫章节把 map 改写成 DaveHighland* / DaveFogBackyardNight，不含 Roof。"""
        seg = self.app.split("static void order_prepare(void)", 1)[1].split("\n}", 1)[0]
        self.assertIn('"DaveHighlandDay"', seg)
        self.assertIn('"DaveHighlandNight"', seg)
        self.assertNotIn('"Roof"', seg)
        self.assertNotIn('"RoofNight"', seg)


DATA_PROBE = r"""
#include <stdio.h>
#include <string.h>
#include "orig/td_levels_data.h"
#include "battle_roof_swap.h"

static int ice_cars(const TowerDefenseLevelWaveManagerConfig *m) {
    int n = 0;
    for (int w = 0; w < m->waveCount; ++w)
        for (int k = 0; k < m->wave[w].spawnCount; ++k) {
            const char *nm = m->wave[w].spawn[k].zombie;
            if (nm && !strncmp(nm, "ZombieZamboni", 13)) n += m->wave[w].spawn[k].num;
        }
    return n;
}

int main(void) {
    int roof = 0, swapped_levels = 0, before = 0, after = 0, bad = 0;
    printf("levels=%d\n", TD_LEVEL_TABLE_COUNT);
    for (int i = 0; i < TD_LEVEL_TABLE_COUNT; ++i) {
        const TowerDefenseLevelConfig *lv = &TD_LEVEL_TABLE[i];
        int is_roof = lv->map && (!strcmp(lv->map, "Roof") || !strcmp(lv->map, "RoofNight"));
        int b = ice_cars(&lv->waveManager);
        const TowerDefenseLevelWaveManagerConfig *r = roof_icecar_swap(lv, &lv->waveManager);
        int a = ice_cars(r);
        if (is_roof) {
            roof++;
            before += b; after += a;
            if (b > 0) { swapped_levels++; printf("ROOF %s ice %d -> %d\n", lv->name, b, a); }
            if (a != 0) { printf("BAD %s still ice\n", lv->name); bad++; }
        } else {
            if (r != &lv->waveManager) { printf("BAD %s non-roof pointer\n", lv->name); bad++; }
            if (b != a) { printf("BAD %s non-roof ice %d->%d\n", lv->name, b, a); bad++; }
            if (b) printf("KEEP %s ice %d\n", lv->name, b);
        }
    }
    printf("roof=%d swapped=%d ice %d->%d bad=%d\n", roof, swapped_levels, before, after, bad);
    return bad ? 1 : 0;
}
"""


class TestRoofRealLevelTable(unittest.TestCase):
    """端到端：拿真实的 170 关关卡表跑一遍，验证替换范围就是屋顶 5 关。"""

    @classmethod
    def setUpClass(cls):
        cc = os.environ.get("CC") or shutil.which("cc") or shutil.which("gcc")
        if not cc:
            raise unittest.SkipTest("no C compiler")
        cls.tmp = tempfile.mkdtemp()
        src = Path(cls.tmp) / "probe_data.c"
        src.write_text(DATA_PROBE, encoding="utf-8")
        exe = Path(cls.tmp) / "probe_data"
        incs = ["-I" + str(SRC), "-I" + str(BATTLE), "-I" + str(SRC / "orig"),
                "-I" + str(SRC / "gameplay")]
        proc = subprocess.run([cc, "-std=c11", "-O0", "-w", *incs, str(src), "-o", str(exe)],
                              capture_output=True, text=True)
        if proc.returncode != 0:
            raise AssertionError("data probe build failed:/n" + proc.stderr[:2000])
        cls.run_proc = subprocess.run([str(exe)], capture_output=True, text=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def test_probe_passes(self):
        self.assertEqual(self.run_proc.returncode, 0, self.run_proc.stdout[-3000:])

    def test_exactly_five_main_roof_levels_swapped(self):
        for nm in ("Level5_8", "Level5_9", "Level6_6", "Level6_7", "Level6_9"):
            self.assertIn("ROOF %s ice" % nm, self.run_proc.stdout, self.run_proc.stdout)
        self.assertIn("roof=20 swapped=5 ice 64->0 bad=0", self.run_proc.stdout.replace(" ", "")
                      if False else self.run_proc.stdout.splitlines()[-1])

    def test_non_roof_ice_cars_kept(self):
        for nm in ("Level3_6", "Level4_7", "Level8_14", "Level9_8", "Level5_14"):
            self.assertIn("KEEP %s ice" % nm, self.run_proc.stdout, self.run_proc.stdout)



class TestRoofSwapBehaviour(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = os.environ.get("CC") or shutil.which("cc") or shutil.which("gcc")
        if not cc:
            raise unittest.SkipTest("no C compiler")
        cls.tmp = tempfile.mkdtemp()
        src = Path(cls.tmp) / "probe.c"
        src.write_text(PROBE, encoding="utf-8")
        incs = ["-I" + str(SRC), "-I" + str(BATTLE)]
        exe = Path(cls.tmp) / "probe"
        proc = subprocess.run([cc, "-std=c11", "-O0", "-w", *incs, str(src), "-o", str(exe)],
                              capture_output=True, text=True)
        if proc.returncode != 0:
            raise AssertionError("probe build failed:\n" + proc.stderr[:2000])
        cls.run_proc = subprocess.run([str(exe)], capture_output=True, text=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def test_probe_passes(self):
        self.assertEqual(self.run_proc.returncode, 0,
                         "屋顶冰车替换不符:\n" + self.run_proc.stdout + self.run_proc.stderr)

    def test_all_checks_ok(self):
        self.assertNotIn("FAIL", self.run_proc.stdout, self.run_proc.stdout)
        self.assertGreaterEqual(self.run_proc.stdout.count(" ok"), 20, self.run_proc.stdout)

    def _ok(self, tag):
        for line in self.run_proc.stdout.splitlines():
            if line.startswith(tag) and line.rstrip().endswith("ok"):
                return True
        return False

    def test_non_roof_untouched(self):
        for m in ("Frontlawn", "Backyard", "DaveHighlandDay", "DaveHighlandNight",
                  "UndeadVillageEmpty", "LaboratoryAlert"):
            self.assertTrue(self._ok("non-roof %s: untouched" % m), self.run_proc.stdout)


if __name__ == "__main__":
    unittest.main()
