# -*- coding: utf-8 -*-
"""v340 辣椒小喷菇：卡池登记 + 色相角度校准。

维护者反馈（2026-12-13）：
  「辣椒小喷菇是第几关获得的？那个卡图和待机动画对不上（本体是红色的，
    但是卡图变成了紫色的）」「选卡的时候找不到这个植物，只能在图鉴里看到」
  「我希望这个植物是砖红伞盖的」

查出两件事，都不是「卡图画错」：

1) **选卡里看不到**：选卡网格遍历的是卡池表 `PacketCategoryEntry`
   （`orig/td_packet_categories.h` 生成 + `gameplay/packet_extra.h` 手工叠加），
   不是 `TD_PLANTS`。v316 加植物时只写了 `TD_PLANTS`，没登记卡池，
   于是「图鉴有、战场能种、选卡一张也看不到」——v247 注释里写的就是这个坑。

2) **颜色不对**：v316 按「母本小喷菇是绿相 120°，+240° 就是红」定角，但实测
   源页 `PuffShroom/Idle__part000.png` 伞盖主色是 h≈311°（品红紫），
   +240° → 191°（青绿），根本不是辣椒红。要砖红应 +50°（311+50≈1）。
   后缀同步由 `@hue240` 改成 `@hue50`，避免键名与实际角度不符。
"""

import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
HUE_H = SRC / "rendering" / "sprite_hue.h"
HUE_C = SRC / "rendering" / "sprite_hue.c"
CACHE = SRC / "animation" / "png_sprite_cache.c"
IDLE = SRC / "animation" / "plant_idle_catalog.h"
EXTRA = SRC / "gameplay" / "packet_extra.h"


def read(p):
    return p.read_text(encoding="utf-8")


PROBE = r"""
#include <stdio.h>
#include <string.h>

#include "sprite_hue.h"

/* sprite_hue.c 里 sprite_hue_rotate_texture() 在非 PVZ_VITA_BUILD 分支会调用
 * 这几个 vita2d 接口；本探针只跑纯像素的 sprite_hue_rotate_rgba()，
 * 给同签名空桩即可让翻译单元链接通过（类型来自同一份 stub vita2d.h）。 */
vita2d_texture *vita2d_texture_get_datap(const vita2d_texture *t) { (void)t; return 0; }
unsigned int    vita2d_texture_get_width(const vita2d_texture *t) { (void)t; return 0; }
unsigned int    vita2d_texture_get_height(const vita2d_texture *t) { (void)t; return 0; }
unsigned int    vita2d_texture_get_stride(const vita2d_texture *t) { (void)t; return 0; }

static int fails;

static void px(unsigned char *p, int r, int g, int b, int a) {
    p[0] = (unsigned char)r; p[1] = (unsigned char)g;
    p[2] = (unsigned char)b; p[3] = (unsigned char)a;
}

/* 色相：返回 0..359 */
static int hue_of(const unsigned char *p) {
    int mx = p[0] > p[1] ? p[0] : p[1];
    if (p[2] > mx) mx = p[2];
    int mn = p[0] < p[1] ? p[0] : p[1];
    if (p[2] < mn) mn = p[2];
    int d = mx - mn;
    if (mx == 0 || d == 0) return 0;
    float hh;
    if (mx == p[0])      hh = (float)(p[1] - p[2]) / (float)d;
    else if (mx == p[1]) hh = 2.0f + (float)(p[2] - p[0]) / (float)d;
    else                 hh = 4.0f + (float)(p[0] - p[1]) / (float)d;
    hh *= 60.0f;
    while (hh < 0.0f) hh += 360.0f;
    return (int)(hh + 0.5f) % 360;
}

int main(void) {
    printf("SPRITE_HUE_RED_DEG=%d\n", SPRITE_HUE_RED_DEG);

    /* 1) 源页伞盖的真实主色：品红紫 h≈311 */
    unsigned char a[4];
    px(a, 194, 60, 180, 255);
    int h0 = hue_of(a);
    printf("cap_src_hue=%d\n", h0);

    /* 2) 当前角度：应把品红转成红系（h 落在 340..360 或 0..25） */
    sprite_hue_rotate_rgba(a, 1, 1, 4, SPRITE_HUE_RED_DEG);
    int h1 = hue_of(a);
    int red_ok = (h1 <= 25 || h1 >= 340);
    printf("cap_after_hue=%d red=%d rgb=(%d,%d,%d)\n", h1, red_ok, a[0], a[1], a[2]);
    if (!red_ok) fails++;
    if (!(a[0] > a[1] && a[0] > a[2])) { printf("FAIL red channel not dominant\n"); fails++; }

    /* 3) 对照：旧的 +240 会转成青（190 附近），证明改角度的必要性 */
    unsigned char b[4];
    px(b, 194, 60, 180, 255);
    sprite_hue_rotate_rgba(b, 1, 1, 4, 240);
    int h2 = hue_of(b);
    printf("cap_with_240=%d cyan=%d\n", h2, (h2 > 160 && h2 < 220));
    if (!(h2 > 160 && h2 < 220)) { printf("FAIL 240 was expected cyan\n"); fails++; }

    /* 4) 灰 / 黑 / 白 不动（旋转色相 ≠ 滤镜） */
    unsigned char g[12];
    px(g + 0, 128, 128, 128, 255);
    px(g + 4, 0, 0, 0, 255);
    px(g + 8, 255, 255, 255, 255);
    px(g + 12 - 12, 128, 128, 128, 255);
    sprite_hue_rotate_rgba(g, 3, 1, 12, SPRITE_HUE_RED_DEG);
    if (!(g[0] == 128 && g[1] == 128 && g[2] == 128)) { printf("FAIL gray changed\n"); fails++; }
    if (!(g[4] == 0 && g[5] == 0 && g[6] == 0)) { printf("FAIL black changed\n"); fails++; }
    if (!(g[8] == 255 && g[9] == 255 && g[10] == 255)) { printf("FAIL white changed\n"); fails++; }
    printf("neutral_kept=1\n");

    /* 5) alpha 原样保留（飞卡淡出 / 半透明靠它） */
    unsigned char t[4];
    px(t, 194, 60, 180, 77);
    sprite_hue_rotate_rgba(t, 1, 1, 4, SPRITE_HUE_RED_DEG);
    printf("alpha=%d\n", t[3]);
    if (t[3] != 77) { printf("FAIL alpha changed\n"); fails++; }

    /* 6) stride 不合法时安全放弃（不越界写） */
    unsigned char s[4];
    px(s, 194, 60, 180, 255);
    sprite_hue_rotate_rgba(s, 1, 1, 2, SPRITE_HUE_RED_DEG);   /* stride < w*4 */
    if (!(s[0] == 194 && s[1] == 60 && s[2] == 180)) { printf("FAIL bad stride touched\n"); fails++; }
    printf("bad_stride_safe=1\n");

    printf(fails ? "RESULT=FAIL\n" : "RESULT=OK\n");
    return fails ? 1 : 0;
}
"""


class TestJalaPuffStatic(unittest.TestCase):
    """源码静态锁：角度、后缀、卡池、目录四者必须一致。"""

    def test_hue_deg_is_50(self):
        s = read(HUE_H)
        m = re.search(r"#define\s+SPRITE_HUE_RED_DEG\s+(-?\d+)", s)
        self.assertIsNotNone(m, s[:800])
        self.assertEqual(int(m.group(1)), 50, "砖红需要 +50°，不是 +240°")

    def test_suffix_matches_angle(self):
        s = read(CACHE)
        self.assertIn('#define PNG_HUE_SUFFIX "@hue50"', s)
        self.assertIn("#define PNG_HUE_SUFFIX_LEN 6", s)
        self.assertNotIn("@hue240", s)

    def test_idle_catalog_points_to_hue50(self):
        s = read(IDLE)
        self.assertIn('{"PlantJalaPuffShroom", "plants_anim/PuffShroom/Idle.png@hue50", 17, 12.000000f}', s)
        self.assertNotIn("@hue240", s)

    def test_no_stale_hue240_anywhere(self):
        hits = []
        for p in SRC.rglob("*"):
            if p.suffix not in (".c", ".h"):
                continue
            try:
                if "@hue240" in p.read_text(encoding="utf-8"):
                    hits.append(str(p.relative_to(ROOT)))
            except UnicodeDecodeError:
                pass
        self.assertEqual(hits, [], "旧后缀残留：%s" % hits)

    def test_packet_extra_registers_four_banks(self):
        s = read(EXTRA)
        banks = ("GeneralPlant", "GeneralPlantNoSun",
                 "GeneralPlantNoLeaf", "GeneralPlantNoOriginal")
        for b in banks:
            pat = r'\{"%s",\s+"White",\s+"PlantJalaPuffShroom"\}' % b
            self.assertRegex(s, pat, "卡池缺 %s 的辣椒小喷菇" % b)
        self.assertEqual(s.count('"PlantJalaPuffShroom"'), 4)

    def test_generated_packet_table_untouched(self):
        """生成表不许手改 —— 登记只能落在 packet_extra.h。"""
        gen = SRC / "orig" / "td_packet_categories.h"
        self.assertNotIn("JalaPuffShroom", read(gen))


class TestHueBehaviour(unittest.TestCase):
    """编译探针：真跑 sprite_hue.c，验证红/中性/alpha/越界保护。"""

    @classmethod
    def setUpClass(cls):
        cc = os.environ.get("CC") or shutil.which("cc") or shutil.which("gcc")
        if not cc:
            raise unittest.SkipTest("no C compiler")
        cls.tmp = tempfile.mkdtemp()
        # sprite_hue.h 无条件 include <vita2d.h>；编译机没有 VitaSDK 的头，
        # 这里给一份最小桩（只有 sprite_hue.c 在非 Vita 分支真正会调到的四个
        # 访问器），探针自己给出同签名空实现。
        stub = Path(cls.tmp) / "vita2d.h"
        stub.write_text(
            "#ifndef VITA2D_H_PROBE_STUB\n#define VITA2D_H_PROBE_STUB\n"
            "typedef struct vita2d_texture vita2d_texture;\n"
            "vita2d_texture *vita2d_texture_get_datap(const vita2d_texture *t);\n"
            "unsigned int vita2d_texture_get_width(const vita2d_texture *t);\n"
            "unsigned int vita2d_texture_get_height(const vita2d_texture *t);\n"
            "unsigned int vita2d_texture_get_stride(const vita2d_texture *t);\n"
            "#endif\n", encoding="utf-8")
        src = Path(cls.tmp) / "probe_hue.c"
        src.write_text(PROBE, encoding="utf-8")
        exe = Path(cls.tmp) / "probe_hue"
        proc = subprocess.run(
            [cc, "-std=c11", "-O1", "-w",
             "-I" + str(cls.tmp), "-I" + str(SRC / "rendering"),
             str(src), str(HUE_C), "-lm", "-o", str(exe)],
            capture_output=True, text=True)
        if proc.returncode != 0:
            raise AssertionError("hue probe build failed:\n" + proc.stderr[:2000])
        cls.run_proc = subprocess.run([str(exe)], capture_output=True, text=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def test_probe_ok(self):
        self.assertEqual(self.run_proc.returncode, 0, self.run_proc.stdout + self.run_proc.stderr)

    def test_degree_is_50(self):
        self.assertIn("SPRITE_HUE_RED_DEG=50", self.run_proc.stdout)

    def test_cap_becomes_red(self):
        m = re.search(r"cap_after_hue=(\d+) red=1", self.run_proc.stdout)
        self.assertIsNotNone(m, self.run_proc.stdout)

    def test_old_240_was_cyan(self):
        self.assertIn("cyan=1", self.run_proc.stdout)

    def test_neutral_and_alpha(self):
        out = self.run_proc.stdout
        self.assertIn("neutral_kept=1", out)
        self.assertIn("alpha=77", out)
        self.assertIn("bad_stride_safe=1", out)


class TestUnlockLevel(unittest.TestCase):
    """获得关卡口径：6-12（Dave6_11），旧存档 Dave6_12 继续认。"""

    def test_reward_on_dave6_11(self):
        s = read(SRC / "orig" / "td_plant_unlocks.h")
        self.assertIn('{"Dave6_11", "PlantJalaPuffShroom"}', s)

    def test_legacy_dave6_12_kept(self):
        s = read(SRC / "orig" / "td_plant_unlocks.h")
        i = s.index("PLANT_UNLOCK_LEGACY_REWARDS[]")
        self.assertIn('{"Dave6_12", "PlantJalaPuffShroom"}', s[i:])

    def test_dave6_11_in_main_order(self):
        s = read(SRC / "orig" / "td_level_order.h")
        self.assertIn('"Dave6_11"', s)


if __name__ == "__main__":
    unittest.main()
