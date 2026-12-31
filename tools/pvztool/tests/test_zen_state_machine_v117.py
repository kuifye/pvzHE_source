"""v117 禅境花园状态机：补齐「每帧刷新需求」，修掉 FULL 植物跨天僵死。

维护者 2026-11-06 21:4x 先要求「研究状态机」，研究结论见
`work/禅境花园-状态机研究-2026-11-06.md`，随后选 **A：保持原版 XPLAT 口径，只修卡死**。

根因：原版 `ZenGardenUpdate()`（`ZenGarden.cpp:1740-1776`）每帧先
`UpdatePlantNeeds()` 再逐株 `PottedPlantUpdate()`；移植版以前只在 6 个事件点
（启动 / 进入场景 / 切花园 / 卖花 / 用工具 / 调试快进）调 `zen_refresh_needs()`。
FULL 植物喂满水、虫剂或留声机需求未满足就跨天时，`should_refresh_need()` 会让
`zen_get_need()` 在 :185 直接返回 NONE，而 `times_fed` 仍是满的 ——
没需求气泡、不发光、不产币、任何工具都被拒，只有退出重进 / 切花园才解锁。

改动只在 `scene_zen.c::zen_update()` 补一行每帧刷新 + `zen_model.c` 把
`zen_refresh_needs()` 做成幂等。**不动数值、不动 ZenPotted 结构、不动 zen.dat 版本**。

本测试同时把原来游离在构建之外的 `native/pc/test_zen_model.c` 接进 unittest 体系。
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
ZEN = SRC / "zen"
SCENES = SRC / "scenes"
PC = ROOT / "native" / "pc"
HOST_PROBE = ROOT / "tools" / "host_probe"


def _cc():
    return shutil.which("cc") or shutil.which("gcc")


class ZenExistingPcUnittestTest(unittest.TestCase):
    """把 native/pc/test_zen_model.c 接进回归：它以前没被 build.sh / unittest 跑过。"""

    def test_pc_unittest_all_pass(self):
        cc = _cc()
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / "test_zen"
            subprocess.run(
                [cc, "-std=c11", "-I" + str(SRC),
                 str(ZEN / "zen_model.c"), str(PC / "test_zen_model.c"),
                 "-o", str(exe)],
                check=True, capture_output=True, cwd=str(ROOT))
            res = subprocess.run([str(exe)], capture_output=True, text=True,
                                 cwd=str(ROOT))
            self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
            self.assertIn("ALL PASS (0 failures)", res.stdout)
            self.assertNotIn("FAIL:", res.stdout)


class ZenCrossDayRecoveryProbeTest(unittest.TestCase):
    """真编译 zen_model.c，对照修复前卡死 / 修复后恢复，并验证无副作用。"""

    def test_cross_day_recovery(self):
        cc = _cc()
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / "zen_sm"
            subprocess.run(
                [cc, "-std=c11", "-I" + str(SRC),
                 str(HOST_PROBE / "zen_state_machine_probe.c"),
                 str(ZEN / "zen_model.c"), "-o", str(exe)],
                check=True, capture_output=True, cwd=str(ROOT))
            res = subprocess.run([str(exe)], capture_output=True, text=True,
                                 cwd=str(ROOT))
            out = res.stdout
            self.assertEqual(res.returncode, 0, out + res.stderr)
            # 修复前：同一状态跨天后卡死（无需求、无产币、fed 仍满）
            self.assertIn("OLD_STUCK yes", out)
            # 修复后：恢复成 WATER、fed 清零，且不多吐一枚币
            self.assertIn("NEW_RECOVERED yes", out)
            self.assertIn("need=WATER fed=0/5", out)
            # 每帧刷新不能把刚浇的水计数反复清掉
            self.assertIn("REWATER watered=5 need=PHONO", out)
            # 重新满足需求后回到发光态并继续产币
            self.assertIn("REHAPPY yes", out)
            self.assertIn("REPRODUCE delta=25 yes", out)
            self.assertIn("RESULT PASS", out)


class ZenStateMachineSourceContractTest(unittest.TestCase):
    """源码契约：刷新顺序、幂等保护、以及「A 方案不许动数值/存档」。"""

    def setUp(self):
        self.scene = (SCENES / "scene_zen.c").read_text(
            encoding="utf-8", errors="replace")
        self.model = (ZEN / "zen_model.c").read_text(
            encoding="utf-8", errors="replace")
        self.hdr = (ZEN / "zen_garden.h").read_text(
            encoding="utf-8", errors="replace")

    def test_update_refreshes_before_producing(self):
        self.assertIn("void zen_update(float dt) {", self.scene)
        body = self.scene.split("void zen_update(float dt) {", 1)[1]
        self.assertIn("zen_refresh_needs();", body)
        self.assertIn("zen_tick();", body)
        # 顺序必须是先刷新再产币，否则刚跨天那一帧会多吐一枚币
        self.assertLess(body.index("zen_refresh_needs();"),
                        body.index("zen_tick();"))
        self.assertIn("ZenGarden.cpp:1740-1776", body)

    def test_refresh_is_idempotent(self):
        # 每帧调用后，非水生分支在玩家浇第一口水前会被反复触发
        self.assertIn("if (p->times_fed == 0 && p->need == ZEN_NEED_NONE) continue;",
                      self.model)
        self.assertIn("if (p->last_watered == now && p->need == need) continue;",
                      self.model)

    def test_no_rule_or_save_format_change(self):
        # A 方案：保持原版口径。币面值、成长阶段数、容量都不许变。
        # （v163 之后存档版本从 1 升到 2，见下面那组断言：允许新增字段，
        #   但必须保留 v1 读取路径，老存档不能被读废。）
        for token in ("#define ZEN_COIN_SILVER  25",
                      "#define ZEN_COIN_GOLD    50",
                      "#define ZEN_COIN_DIAMOND 100",
                      "#define ZEN_MAX_PLANTS 32",
                      "enum { ZEN_AGE_SPROUT = 0, ZEN_AGE_SMALL = 1, "
                      "ZEN_AGE_MEDIUM = 2, ZEN_AGE_FULL = 3 };"):
            self.assertIn(token, self.hdr)
        # v163 起存档升到 v2（ZenPotted 尾部多了 facing_left）。升级本身是允许的，
        # 但不能把老 zen.dat 读废：必须保留 v1 的逐字段兼容路径。
        self.assertIn("#define ZEN_SAVE_VERSION 2", self.model)
        self.assertIn("int version = ZEN_SAVE_VERSION;", self.model)
        self.assertIn("} ZenPottedV1;", self.model)
        self.assertIn("(version != 1 && version != ZEN_SAVE_VERSION)", self.model)
        self.assertNotIn("growth_value", self.hdr)
        self.assertNotIn("water_value", self.hdr)


if __name__ == "__main__":
    unittest.main()
