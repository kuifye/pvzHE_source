# -*- coding: utf-8 -*-
"""v139：僵尸图鉴补齐。

用户 2026-11-08 反馈：「僵尸图鉴没做」——点进图鉴的僵尸页，25 个窗口全是空的、
右边写「尚未发现」。

原因：`known()` 对僵尸用 `almanac_zombie_defeated()`，而 `almanac_record_defeat()`
在整棵树里**没有任何调用点**，所以 199 个僵尸一个都不会「已发现」；
而且 `td_almanac_zombies.h` 只有「名字 + 一句话」，没有原作的图鉴正文。

口径（v139）：
  - 收录 TD_ZOMBIE_DEFS 全部 199 种，全部可见，不做解锁门槛；
    其中 145 种用原作 packet 的完整图鉴正文（血量/佩戴/类型/速度/特点/弱点…，
    见 work/zombie_raw.json），其余基础僵尸用 「中文名 + 简介 + 本作数值」。
  - 右侧版面 = 名字 + 一句话简介 + 原作 handbookDescribe 正文
    （血量 / 伤害 / 佩戴 / 类型 / 速度 / 特点 / 弱点 …）。
  - v140：版面数值改为对齐原作 InformationPanelZombie.tscn（名字落在卡面
    中段色块 308..338、正文进羊皮纸 339..486），超长条目点卡面翻页。
  - 网格/立绘都通过表里的名字用 td_zombie_find() 换算精灵下标，不再假设
    「图鉴下标 == TD_ZOMBIE_DEFS 下标」。
"""
import json
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
ORIG = SRC / "orig"
SCENES = SRC / "scenes"

EXPECTED_COUNT = 199

PROBE = r'''#include <stdio.h>
#include <string.h>
#include "orig/td_zombie.h"
#include "orig/td_almanac_zombies.h"

int main(void) {
    int n = (int)(sizeof(ALMANAC_ZOMBIES) / sizeof(ALMANAC_ZOMBIES[0]));
    int empty_field = 0, dup = 0, unresolved = 0, no_handbook = 0, no_stat = 0;
    int has_hp = 0;
    printf("COUNT %d\n", n);
    for (int i = 0; i < n; i++) {
        const AlmanacZombieInfo *a = &ALMANAC_ZOMBIES[i];
        if (!a->name || !*a->name || !a->title || !*a->title ||
            !a->description || !*a->description || !a->handbook || !*a->handbook) {
            empty_field++;
            printf("EMPTY %s\n", a->name ? a->name : "(null)");
        }
        if (!a->handbook || !*a->handbook) no_handbook++;
        /* 正文必须是「键：值」结构（召唤物只有威力/特性，没有血量） */
        else if (!strstr(a->handbook, "："))
            no_stat++;
        else if (strstr(a->handbook, "血量"))
            has_hp++;
        if (!td_zombie_find(a->name)) {
            unresolved++;
            printf("UNRESOLVED %s\n", a->name);
        }
        for (int j = 0; j < i; j++)
            if (!strcmp(a->name, ALMANAC_ZOMBIES[j].name)) dup++;
    }
    printf("EMPTY_FIELD %d\n", empty_field);
    printf("DUP %d\n", dup);
    printf("UNRESOLVED %d\n", unresolved);
    printf("NO_HANDBOOK %d\n", no_handbook);
    printf("NO_STAT %d\n", no_stat);
    printf("HAS_HP %d\n", has_hp);

    /* 抽样：确认中文名/正文真的落到精灵表对应项上 */
    const char *pick[] = { "ZombieNormal", "ZombieAxe", "ZombieBalloon" };
    for (unsigned k = 0; k < sizeof(pick) / sizeof(pick[0]); k++) {
        const TowerDefenseZombieDef *d = td_zombie_find(pick[k]);
        int hit = -1;
        for (int i = 0; i < n; i++)
            if (!strcmp(ALMANAC_ZOMBIES[i].name, pick[k])) hit = i;
        printf("SAMPLE %s def=%d entry=%d\n", pick[k], d ? (int)(d - TD_ZOMBIE_DEFS) : -1, hit);
    }

    int ok = (n == 199) && !empty_field && !dup && !unresolved &&
             !no_handbook && !no_stat && has_hp >= 190;
    printf("RESULT %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
'''


class ZombieAlmanacTableTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.header = (ORIG / "td_almanac_zombies.h").read_text(
            encoding="utf-8", errors="replace")
        cls.zb = (ORIG / "td_zombie.h").read_text(
            encoding="utf-8", errors="replace")

    def _entries(self):
        body = self.header.split("ALMANAC_ZOMBIES[] = {", 1)[1]
        return re.findall(r'\{\s*"([^"]*)",\s*"([^"]*)",\s*"([^"]*)",\s*"((?:[^"\\]|\\.)*)"\s*\}',
                          body)

    def test_entry_count(self):
        rows = self._entries()
        self.assertEqual(len(rows), EXPECTED_COUNT, "图鉴条目数应等于有卡的僵尸数")

    def test_fields_present(self):
        for name, title, desc, book in self._entries():
            self.assertTrue(name and title and desc, name)
            self.assertTrue(book, name)
            # 中文名不能还是 saveKey
            self.assertNotEqual(name, title, name)
            self.assertIn("：", book, name)

    def test_most_entries_have_hp(self):
        books = [r[3] for r in self._entries()]
        self.assertGreaterEqual(sum(1 for b in books if "血量" in b), 190,
                                "绝大多数条目应带血量字段（召唤物除外）")

    def test_no_duplicates(self):
        names = [r[0] for r in self._entries()]
        self.assertEqual(len(names), len(set(names)))

    def test_every_entry_resolves_to_def(self):
        defs = set(re.findall(r'^\s*\{\s*"([^"]+)"',
                              self.zb.split("TD_ZOMBIE_DEFS[] = {", 1)[1]
                              .split("\n};", 1)[0], re.M))
        self.assertEqual(len(defs), 199)
        for name, _t, _d, _b in self._entries():
            self.assertIn(name, defs, "图鉴条目在 TD_ZOMBIE_DEFS 里找不到：" + name)

    def test_covers_every_zombie_def(self):
        """199 种僵尸一种都不能漏 —— 少了普通僵尸会显得图鉴没做完。"""
        defs = set(re.findall(r'^\s*\{\s*"([^"]+)"',
                              self.zb.split("TD_ZOMBIE_DEFS[] = {", 1)[1]
                              .split("\n};", 1)[0], re.M))
        names = {r[0] for r in self._entries()}
        self.assertEqual(names, defs)
        # 换护甲的变体在列表内（各自是一套卡），但同名护甲卡本身不该被当成独立条目
        self.assertIn("ZombieNormalCone", names)
        self.assertIn("ZombieNormal", names)

    def test_rich_text_for_every_packet_zombie(self):
        """有原作卡包的僵尸必须用原作正文，不能被数值兜底段覆盖掉。"""
        raw = ROOT / "work" / "zombie_raw.json"
        if not raw.exists():
            self.skipTest("work/zombie_raw.json 不在，跳过数据源比对")
        d = json.loads(raw.read_text(encoding="utf-8"))
        rich = {n for n in d["defs"] if n in d["packets"] and d["packets"][n].get("handbook")}
        got = {r[0]: r[3] for r in self._entries()}
        self.assertEqual(len(rich), 145)
        low = [n for n in rich if got[n].startswith("血量：") and "\\n" not in got[n]]
        self.assertEqual(low, [], "这些僵尸只有数值段、丢了原作正文")


class ZombieAlmanacProbeTest(unittest.TestCase):
    def test_probe(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            probe = tmp / "probe_za.c"
            probe.write_text(PROBE, encoding="utf-8")
            out = tmp / "probe_za"
            includes = [ROOT / "tools" / "host_probe" / "stub", SRC,
                        SRC / "animation", SRC / "battle", SRC / "gameplay",
                        SRC / "orig", SRC / "platform", SRC / "rendering"]
            cmd = [cc, "-O0", "-w"]
            cmd += ["-I" + str(p) for p in includes]
            cmd += [str(probe), "-o", str(out)]
            cp = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(cp.returncode, 0, cp.stderr)
            res = subprocess.run([str(out)], capture_output=True, text=True)
            text = res.stdout
            self.assertEqual(res.returncode, 0, text + res.stderr)
            self.assertIn("COUNT 199", text, text)
            for tag in ("EMPTY_FIELD 0", "DUP 0", "UNRESOLVED 0",
                        "NO_HANDBOOK 0", "NO_STAT 0", "RESULT PASS"):
                self.assertIn(tag, text, text)
            self.assertIn("SAMPLE ZombieNormal def=", text)


class ZombieAlmanacSourceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scene = (SCENES / "scene_almanac.c").read_text(
            encoding="utf-8", errors="replace")
        cls.layout = (SCENES / "almanac_layout.h").read_text(
            encoding="utf-8", errors="replace")

    def test_no_defeat_gating(self):
        # 僵尸侧不再依赖击杀记录（该记录从来没人写过，导致整页空白）
        self.assertNotIn("almanac_zombie_defeated(TD_ZOMBIE_DEFS[idx].name)", self.scene)
        # v217：植物页按获得顺序重排，取行改走 plant_at(idx)。
        self.assertIn("return view==1?app_plant_unlocked(plant_at(idx)->saveName):1;",
                      self.scene)

    def test_total_uses_table(self):
        self.assertIn("static int zcount(void){return (int)(sizeof(ALMANAC_ZOMBIES)",
                      self.scene)
        self.assertIn("static int total(void){return view==1?TD_PLANT_COUNT:zcount();}",
                      self.scene)
        self.assertNotIn("TD_ZOMBIE_DEF_COUNT", self.scene)

    def test_index_decoupled_from_def_index(self):
        # 网格与立绘都必须经 zdef() 换算，不能直接把「图鉴下标」当精灵下标
        self.assertIn("static int zdef(int i){const TowerDefenseZombieDef *d="
                      "(i>=0&&i<zcount())?td_zombie_find(ALMANAC_ZOMBIES[i].name):NULL;",
                      self.scene)
        self.assertIn("int zd=zdef(j);if(zd>=0)draw_zombie_sprite(zd,x+45,y+3,60,"
                      "ZS_WALK,0,elapsed,1,1,0,0,0);", self.scene)
        self.assertIn("int zd=zdef(focus);if(zd>=0)draw_zombie_sprite(zd,745,100,170,"
                      "ZS_WALK,0,elapsed,1,1,0,0,0);", self.scene)
        self.assertNotIn("draw_zombie_sprite(j,x+45", self.scene)
        self.assertNotIn("draw_zombie_sprite(focus,745", self.scene)

    def test_detail_uses_handbook(self):
        self.assertIn("info->title", self.scene)
        self.assertIn("info->handbook", self.scene)
        self.assertIn("ALM_ZOMBIE_BOOK_SCALE", self.scene)
        # 旧的一行简介（只看 description）必须被正文替换
        self.assertNotIn("wrapped(info?info->description:NULL,582,282,306);", self.scene)

    def test_layout_within_panel(self):
        def num(key):
            m = re.search(r"#define\s+%s\s+(-?\d+\.?\d*)f" % key, self.layout)
            self.assertIsNotNone(m, key)
            return float(m.group(1))

        first = num("ALM_ZOMBIE_BOOK_FIRST")
        bottom = num("ALM_ZOMBIE_BOOK_BOTTOM")
        name_y = num("ALM_ZOMBIE_NAME_Y")
        desc_y = num("ALM_ZOMBIE_DESC_Y")
        lh = num("ALM_ZOMBIE_BOOK_LH")
        scale = num("ALM_ZOMBIE_BOOK_SCALE")
        self.assertLess(name_y, desc_y)
        self.assertLessEqual(desc_y, first)
        # 名字在卡面中段平板色块：立绘透明窗到 278 为止，纸面从 339 起
        self.assertGreaterEqual(name_y, 280.0, "名字不能压在僵尸立绘展示窗里")
        self.assertLessEqual(name_y + 2.4 * 7.0, 339.0, "名字不能压到羊皮纸上")
        # 正文整段都在羊皮纸内：纸面 y 339..486（卡面像素实测）
        self.assertGreaterEqual(first, 339.0)
        self.assertLessEqual(bottom, 486.0, "正文末行不许越出羊皮纸压到木框")
        self.assertGreaterEqual(bottom - first, 10 * lh, "正文至少放得下 10 行")
        # 末行字形高度也算进 maxr，所以画出来的最后一行底边仍在 bottom 以内
        self.assertLessEqual(first + 9 * lh + scale * 7.0, bottom)
        self.assertEqual(num("ALM_ZOMBIE_TEXT_X"), 591.0)
        self.assertEqual(num("ALM_ZOMBIE_TEXT_W"), 303.0)
        # 文本右边界不越纸面 904
        self.assertLessEqual(num("ALM_ZOMBIE_TEXT_X") + num("ALM_ZOMBIE_TEXT_W"), 904.0)

    def test_long_entries_can_be_paged(self):
        """21 条正文超过一页（最长 ZombieBossDave 17 行），卡面放不下要能翻页
        —— 原作这一块是可滚动的 ScrollContainer。"""
        self.assertIn("if(view==2 && inp.tap && inp.tap_x>=551", self.scene)
        self.assertIn("ALM_ZOMBIE_TAP_TOP", self.scene)
        self.assertIn('if(pages>1){snprintf(buf,sizeof(buf),"%d/%d",zpage+1,pages);',
                      self.scene)
        self.assertIn("if(zpage>=pages)zpage=0;", self.scene)


if __name__ == "__main__":
    unittest.main()
