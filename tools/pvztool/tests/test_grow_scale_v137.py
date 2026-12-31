# -*- coding: utf-8 -*-
"""v137：成长类植物「小时候更小、长大后回到烘焙原尺寸」。

用户 2026-11-08 反馈：
  阳光咖啡豆（PlantSunBean）等成长类植物大小不对。设现有小时候为 x、
  长大后为 y；正确应当是小时候 z（z < x）、长大后才是 x。
  并明确：**不要改烘焙参数** —— 一开始就烘得很小，长大后像素会被放大发虚。

口径（v137）：
  烘焙帧按「长大后」尺寸制作（保持高清），运行时把成长后的目标归一化到 1.0：
      小时候 = 1 / growUpSize   （Default 1.25 -> 0.8，Large 1.5 -> 0.667）
      长大后 = 1.0               （烘焙帧原尺寸）
  即 z -> x，而不再是旧的 1.0 -> 1.25。

C 探针真编译 battle_plants.h + plant_behavior.c，逐株验证 8 株成长植物；
源码契约锁住公式，并守门「烘焙尺寸表未被改」。
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
BATTLE = SRC / "battle"
GAMEPLAY = SRC / "gameplay"

GROWERS = [
    ("PlantSunShroom", 1.25),
    ("PlantTwinSunShroom", 1.25),
    ("PlantJalaSunShroom", 1.25),
    ("PlantSunBean", 1.25),
    ("PlantScaredySunShroom", 1.25),
    ("PlantVIPNut", 1.25),
    ("PlantSunpult", 1.25),
    ("PlantSunShroomO", 1.50),
]

PROBE = r'''#include <stdio.h>
#include <string.h>
#include <math.h>
#include "battle_plants.h"

float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f,
      CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;

static int check(const char *tag, int ok) {
    printf("%s %d\n", tag, ok ? 1 : 0);
    return ok;
}

static int feq(float a, float b) { return fabsf(a - b) < 1e-4f; }

static int find_type(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (TD_PLANTS[i].saveName && strcmp(TD_PLANTS[i].saveName, name) == 0)
            return i + 1;   /* type 是 1 基 */
    return 0;
}

static float scale_of(int type, int grown, float anim) {
    Plant p;
    memset(&p, 0, sizeof p);
    p.type = type;
    p.grown = grown;
    p.grow_anim = anim;
    return battle_plant_grow_scale(&p);
}

int main(void) {
    int ok = 1;
    static const char *NAMES[8] = {
        "PlantSunShroom", "PlantTwinSunShroom", "PlantJalaSunShroom",
        "PlantSunBean", "PlantScaredySunShroom", "PlantVIPNut",
        "PlantSunpult", "PlantSunShroomO"
    };
    static const float AFTER[8] = {
        1.25f, 1.25f, 1.25f, 1.25f, 1.25f, 1.25f, 1.25f, 1.50f
    };
    char tag[80];

    for (int k = 0; k < 8; k++) {
        int t = find_type(NAMES[k]);
        snprintf(tag, sizeof tag, "%s_FOUND", NAMES[k]);
        ok &= check(tag, t > 0);
        if (t <= 0) continue;

        PbGrow gw;
        int grows = pb_grow(t, &gw);
        snprintf(tag, sizeof tag, "%s_TABLE", NAMES[k]);
        ok &= check(tag, grows && feq(gw.scale_after, AFTER[k]));

        float base = 1.0f / AFTER[k];
        snprintf(tag, sizeof tag, "%s_BASE", NAMES[k]);
        ok &= check(tag, feq(scale_of(t, 0, 0.0f), base) && base < 1.0f);

        snprintf(tag, sizeof tag, "%s_TWEEN_START", NAMES[k]);
        ok &= check(tag, feq(scale_of(t, 1, 0.0f), base));

        float mid = base + (1.0f - base) * 0.5f;
        snprintf(tag, sizeof tag, "%s_TWEEN_MID", NAMES[k]);
        ok &= check(tag, feq(scale_of(t, 1, 0.5f), mid));

        snprintf(tag, sizeof tag, "%s_GROWN", NAMES[k]);
        ok &= check(tag, feq(scale_of(t, 1, 1.0f), 1.0f));
        ok &= check(tag, feq(scale_of(t, 1, 5.0f), 1.0f));
    }

    /* 不成长的植物必须恒 1.0（不能因为本次归一化被缩小） */
    int non_grower = 0;
    for (int i = 0; i < TD_PLANT_COUNT && !non_grower; i++) {
        PbGrow gw;
        if (pb_grow(i + 1, &gw)) continue;
        if (feq(scale_of(i + 1, 0, 0.0f), 1.0f) &&
            feq(scale_of(i + 1, 1, 1.0f), 1.0f)) non_grower = 1;
    }
    ok &= check("NON_GROWER_IS_1", non_grower);

    if (ok) printf("RESULT PASS\n");
    return ok ? 0 : 1;
}
'''


class GrowScaleProbeTest(unittest.TestCase):
    def test_eight_growers_normalized_to_baked_size(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            probe = tmp / "probe_grow.c"
            probe.write_text(PROBE, encoding="utf-8")
            out = tmp / "probe_grow"
            includes = [
                ROOT / "tools" / "host_probe" / "stub",
                SRC, SRC / "animation", SRC / "battle", SRC / "gameplay",
                SRC / "orig", SRC / "platform", SRC / "rendering", SRC / "debug",
            ]
            cmd = [cc, "-O0", "-w"]
            cmd += ["-I" + str(p) for p in includes]
            cmd += [str(probe), str(GAMEPLAY / "plant_behavior.c"),
                    "-o", str(out), "-lm"]
            compiled = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(compiled.returncode, 0, compiled.stderr)
            res = subprocess.run([str(out)], capture_output=True, text=True)
            text = res.stdout
            self.assertEqual(res.returncode, 0, text + res.stderr)
            self.assertIn("RESULT PASS", text)
            for name, _after in GROWERS:
                for suffix in ("_FOUND", "_TABLE", "_BASE", "_TWEEN_START",
                               "_TWEEN_MID", "_GROWN"):
                    self.assertIn(name + suffix + " 1", text, text)
            self.assertIn("NON_GROWER_IS_1 1", text, text)


class GrowScaleSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.plants_h = (BATTLE / "battle_plants.h").read_text(
            encoding="utf-8", errors="replace")
        cls.render = (BATTLE / "battle_render.c").read_text(
            encoding="utf-8", errors="replace")
        cls.catalog = (SRC / "animation" / "plant_world_size_catalog.h").read_text(
            encoding="utf-8", errors="replace")

    def test_formula_is_normalized(self):
        self.assertIn("float base = 1.0f / gw.scale_after;", self.plants_h)
        self.assertIn("if (!p->grown) return base;", self.plants_h)
        self.assertIn("return base + (1.0f - base) * t;", self.plants_h)
        # 旧实现：未成长直接 1.0、长到 scale_after —— 必须消失
        self.assertNotIn("if (!p || !p->grown) return 1.0f;", self.plants_h)
        self.assertNotIn("return 1.0f + (gw.scale_after - 1.0f) * t;",
                         self.plants_h)
        self.assertIn("v137", self.plants_h)

    def test_render_only_multiplies(self):
        self.assertIn("float gs = battle_plant_grow_scale(p);", self.render)
        self.assertIn("if (gs != 1.0f) { ph *= gs; vh *= gs; }", self.render)

    def test_baked_sizes_untouched(self):
        # 用户明确「不要改烘焙参数」：这几株的世界尺寸必须保持原值
        for needle in (
            '{ "PlantSunBean",   60.00f,   64.00f',
            '{ "PlantSunShroom",   84.00f,   93.00f',
            '{ "PlantTwinSunShroom",   94.00f,  102.00f',
            '{ "PlantSunShroomO",   38.00f,   38.00f',
        ):
            self.assertIn(needle, self.catalog)


if __name__ == "__main__":
    unittest.main()
