"""v116 植物图鉴右侧版面：名字上移 16 / 立绘上移 50 且缩小 20% / 草地上移 15。

用户 2026-11-06 需求（只针对**植物**图鉴，左侧卡片网格、右侧立绘+名字+介绍）：
  1. 植物名字上移 16px；
  2. 右边那张图（植物待机动画 / 图鉴立绘）上移 50px，并缩小 20%；
  3. 立绘背后的草地背景图上移 15px。

测试真编译 almanac_layout.h 校验四个数值与「立绘是否完整落进面板透明窗口」，
再用源码契约锁住：只改植物分支、僵尸分支保持原几何、绘制不再硬编码旧数字。
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
SCENES = SRC / "scenes"


def _cc():
    return shutil.which("cc") or shutil.which("gcc")


class AlmanacLayoutProbeTest(unittest.TestCase):
    """四个微调量的真实数值 + 与面板透明窗口的几何关系，真编译真跑。"""

    def test_offsets_and_window_fit(self):
        cc = _cc()
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            probe = root / "almanac_layout_probe.c"
            probe.write_text(r'''#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "almanac_layout.h"
int main(void) {
    /* 四条需求：相对原始基准的位移 / 缩放 */
    assert(fabsf(ALM_PLANT_NAME_Y     - 239.0f) < 0.001f);  /* 255 - 16 */
    assert(fabsf(ALM_PLANT_ART_BOTTOM - 220.0f) < 0.001f);  /* 270 - 50 */
    assert(fabsf(ALM_PLANT_ART_HEIGHT - 112.0f) < 0.001f);  /* 140 * 0.8 */
    assert(fabsf(ALM_PLANT_GROUND_Y   -  83.0f) < 0.001f);  /*  98 - 15 */
    assert(fabsf(ALM_PLANT_ART_HEIGHT / 140.0f - 0.80f) < 0.0001f);

    /* plant_sprite_draw 以 bottom 为锚：顶边 = bottom - height。
     * 改前 y=130..270 有 48px 被木框/羊皮纸盖住；改后完整落进窗口。 */
    float old_top = 270.0f - 140.0f;
    float new_top = ALM_PLANT_ART_BOTTOM - ALM_PLANT_ART_HEIGHT;
    assert(old_top >= ALM_PLANT_WINDOW_TOP);                 /* 130 >= 97：旧顶边本来在窗口内 */
    assert(270.0f > ALM_PLANT_WINDOW_BOTTOM);                /* 旧底边越出窗口 48px */
    assert(new_top >= ALM_PLANT_WINDOW_TOP - 0.01f);        /* 108 >= 97 */
    assert(ALM_PLANT_ART_BOTTOM <= ALM_PLANT_WINDOW_BOTTOM + 0.01f); /* 220 <= 222 */
    printf("LAYOUT name=%.0f art_bottom=%.0f art_height=%.0f ground=%.0f "
           "old=[%.0f,270] new=[%.0f,%.0f] window=[%.1f,%.1f] PASS\n",
           ALM_PLANT_NAME_Y, ALM_PLANT_ART_BOTTOM, ALM_PLANT_ART_HEIGHT,
           ALM_PLANT_GROUND_Y, old_top, new_top, ALM_PLANT_ART_BOTTOM,
           ALM_PLANT_WINDOW_TOP, ALM_PLANT_WINDOW_BOTTOM);
    return 0;
}
''')
            exe = root / "almanac_layout_probe"
            subprocess.run([cc, "-std=c11", "-I" + str(SCENES),
                            str(probe), "-lm", "-o", str(exe)],
                           check=True, capture_output=True)
            res = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
            self.assertIn("name=239 art_bottom=220 art_height=112 ground=83",
                          res.stdout)
            self.assertIn("old=[130,270] new=[108,220]", res.stdout)
            self.assertIn("PASS", res.stdout)


class AlmanacLayoutSourceContractTest(unittest.TestCase):
    """源码契约：植物分支走共享常量，僵尸分支保持原样。"""

    def setUp(self):
        self.scene = (SCENES / "scene_almanac.c").read_text(
            encoding="utf-8", errors="replace")
        self.hdr = (SCENES / "almanac_layout.h").read_text(
            encoding="utf-8", errors="replace")

    def test_plant_branch_uses_shared_constants(self):
        self.assertIn('#include "almanac_layout.h"', self.scene)
        # 名字
        self.assertIn("draw_text_center(740,ALM_PLANT_NAME_Y,2.4f", self.scene)
        self.assertNotIn("draw_text_center(740,255,2.4f,RGBA8(255,220,100,255),p->cnName)",
                         self.scene)
        # 立绘：底边 + 高度都走常量。v217 起植物页按获得顺序重排，
        # 取行从 TD_PLANTS[focus] 改成 plant_at(focus)，几何量一个都没动。
        self.assertIn("plant_sprite_draw(plant_at(focus)->saveName,745,"
                      "ALM_PLANT_ART_BOTTOM,ALM_PLANT_ART_HEIGHT,elapsed,0,0)",
                      self.scene)
        self.assertNotIn("745,270,140,elapsed", self.scene)
        # 草地：只对植物图鉴上移，僵尸仍用 98
        self.assertIn("tex(ground,625,view==1?ALM_PLANT_GROUND_Y:98.0f,240,182);",
                      self.scene)
        self.assertNotIn("tex(ground,625,98,240,182)", self.scene)

    def test_plant_page_sorted_by_unlock_rank(self):
        # v217：植物图鉴按「关卡获得顺序」排，紫卡（戴夫商店 9 张升级植物）
        # 压在全部普通卡之后（rank 越大越靠后）。排序入口在 app.c，
        # 取行统一走 plant_at()；这三样少一个，顺序就会退回数据表原序。
        self.assertIn("app_plant_unlock_rank", self.scene)
        self.assertIn("static const TowerDefensePlantRow *plant_at(int i)", self.scene)
        self.assertIn("app_plant_unlocked(plant_at(idx)->saveName)", self.scene)

    def test_zombie_branch_untouched(self):
        # 用户只要求植物图鉴：僵尸立绘几何（745/顶边 100/高 170）不许跟着动。
        # v139 补僵尸图鉴时把入参从「图鉴下标」换成 zdef() 换算的精灵下标，
        # 几何量一个都没改。
        self.assertIn("draw_zombie_sprite(zd,745,100,170,ZS_WALK", self.scene)
        self.assertIn("tex(ground,625,view==1?ALM_PLANT_GROUND_Y:98.0f,240,182);",
                      self.scene)
        # 僵尸名字走 ALM_ZOMBIE_NAME_Y 常量（v140 起值随原作 NameLabel 调到 309）
        self.assertRegex(self.scene, r"draw_text_center\(740,ALM_ZOMBIE_NAME_Y,2\.4f")
        self.assertRegex(self.hdr, r"#define ALM_ZOMBIE_NAME_Y\s+309\.0f")
        # 「尚未解锁 / 尚未发现」也不动
        self.assertIn("draw_text_center(740,285,2.2f", self.scene)
        # 介绍与阳光条保持原位置
        self.assertIn("wrapped(plant_desc(p->saveName),582,282,306)", self.scene)
        self.assertIn("draw_text(582,470,1.7f", self.scene)

    def test_header_documents_the_offsets(self):
        for token in ("255.0f - 16.0f", "270.0f - 50.0f",
                      "140.0f * 0.80f", "98.0f  - 15.0f"):
            self.assertIn(token, self.hdr)
        self.assertIn("plant_card.png", self.hdr)
        self.assertIn("plant_sprite.c:177", self.hdr)


if __name__ == "__main__":
    unittest.main()
