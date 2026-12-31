"""v346：辣椒小喷菇的三处修复。

1. `png_sprite_cache.c::page_format()` 拼分页名时把 `@hue50` 整段丢掉了 ——
   页键退化成母本的普通键，色相一次都没旋转。v340 改的 240→50 从来没生效。
2. `plant_visual_action.c` 没有 `PlantJalaPuffShroom` 的 FIRE 条目 ——
   `plant_visual_prepare()` 直接 return，开火永远停在 Idle。
3. `plant_element.h` 火系名单漏了它 —— 自己会结霜、图鉴无标签、
   无第六章火系光晕、种在阳光垫上照样被烧。

第 1 条是根因，用「从源码里抠出 page_format / page_key / key_variant 原样编译」
的方式锁行为，不复制算法，避免测试与实现漂移。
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
CACHE_C = SRC / "animation" / "png_sprite_cache.c"
ACTION_C = SRC / "animation" / "plant_visual_action.c"
ELEMENT_H = SRC / "gameplay" / "plant_element.h"
IDLE_H = SRC / "animation" / "plant_idle_catalog.h"
SIZE_H = SRC / "animation" / "plant_world_size_catalog.h"


def read(p):
    return Path(p).read_text(encoding="utf-8", errors="replace")


def extract_block(text, header, tag):
    """从 header 那一行开始，取到第一个顶格的 `}` 行（含）。"""
    i = text.find(header)
    if i < 0:
        raise AssertionError("%s not found: %r" % (tag, header))
    j = text.find("\n}\n", i)
    if j < 0:
        raise AssertionError("%s has no closing brace" % tag)
    return text[i:j + 3]


class TestSourceLocks(unittest.TestCase):
    def test_page_format_keeps_suffix(self):
        s = read(CACHE_C)
        body = extract_block(s, "static int page_format(char *out,size_t capacity", "page_format")
        self.assertIn("strchr(source,'@')", body,
                      "page_format 必须识别变体后缀分隔符")
        self.assertIn("%03d.png%s", body,
                      "页名格式串必须在 .png 之后接回后缀")
        # 只查 snprintf 的实参，注释里引用旧格式串不算
        self.assertNotRegex(body, r'"%\.\*s__part%03d\.png",\(int\)',
                            "旧的丢后缀格式串必须消失")

    def test_jala_puff_fire_profile(self):
        s = read(ACTION_C)
        m = re.search(
            r'\{"PlantJalaPuffShroom",\s*"([^"]+)",\s*PLANT_VISUAL_FIRE,\s*(\d+),\s*(\d+),\s*([\d.]+)f\}',
            s)
        self.assertIsNotNone(m, "缺少 PlantJalaPuffShroom 的 FIRE 条目")
        path, frames, event, fps = m.group(1), int(m.group(2)), int(m.group(3)), float(m.group(4))
        self.assertEqual(path, "plants_anim/PuffShroom/Fire.png@hue50",
                         "开火页必须带 @hue50，否则闪回母本品红紫")
        self.assertEqual((frames, event, fps), (13, 9, 12.0),
                         "帧数/事件帧/fps 必须与母本小喷菇逐项一致")

    def test_fire_element_listed_and_sorted(self):
        s = read(ELEMENT_H)
        body = extract_block(s, "static inline int plant_is_fire_element", "fire element")
        names = re.findall(r'"(Plant[A-Za-z0-9_]+)"', body)
        self.assertIn("PlantJalaPuffShroom", names, "辣椒小喷菇必须进火系名单")
        self.assertEqual(names, sorted(names),
                         "ids[] 是二分查找表，必须严格字典序；当前失序处：%s" %
                         [p for p, q in zip(names, sorted(names)) if p != q][:5])

    def test_ice_element_listed_and_sorted(self):
        s = read(ELEMENT_H)
        body = extract_block(s, "static inline int plant_is_ice_element", "ice element")
        names = re.findall(r'"(Plant[A-Za-z0-9_]+)"', body)
        self.assertTrue(names)
        self.assertEqual(names, sorted(names),
                         "冰系名单同样必须有序：%s" %
                         [p for p, q in zip(names, sorted(names)) if p != q][:5])

    def test_no_stale_240_comment(self):
        for p in (IDLE_H, SRC / "rendering" / "sprite_hue.h", CACHE_C):
            s = read(p)
            for m in re.finditer(r".*240.*", s):
                line = m.group(0)
                self.assertTrue("误以为" in line or "原本写" in line or "240 度" not in line,
                                "%s 里残留过时的 +240° 说法：%s" % (p.name, line.strip()))

    def test_idle_catalog_uses_hue50(self):
        s = read(IDLE_H)
        self.assertIn('"plants_anim/PuffShroom/Idle.png@hue50"', s)
        self.assertNotIn("@hue240", s)

    def test_size_table_still_alias_only(self):
        """尺寸表是生成表，本名不入表；靠 plant_sprite.c 的函数内别名。"""
        s = read(SIZE_H)
        self.assertNotIn("PlantJalaPuffShroom", s)


PROBE_TMPL = r"""
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>

#define CACHE_STAT(x)
#define PNG_DESAT_SUFFIX "@gray"
#define PNG_DESAT_SUFFIX_LEN 5
#define PNG_HUE_SUFFIX "@hue50"
#define PNG_HUE_SUFFIX_LEN 6

typedef struct {char source[160],page_path[160];uint32_t hash;int page,length,valid;} PageFormat;
static PageFormat page_formats[256];

/* ---- 以下四段逐字取自 png_sprite_cache.c ---- */
$KEY_HASH
$PAGE_KEY
$PAGE_FORMAT
$KEY_VARIANT
/* ---- 取用结束 ---- */

static int fails;
static void chk(const char *tag, int ok) {
    printf("%-52s %s\n", tag, ok ? "ok" : "FAIL");
    if (!ok) ++fails;
}

int main(void) {
    char out[160], out4[160], key[160], plain[160];
    const char *suffixed = "plants_anim/PuffShroom/Idle.png@hue50";
    const char *plainpage = "plants_anim/PuffShroom/Idle.png";

    int n = page_format(out, sizeof(out), suffixed, 0);
    chk("page0 keeps suffix", n > 0 && !strcmp(out, "plants_anim/PuffShroom/Idle__part000.png@hue50"));
    n = page_format(out4, sizeof(out4), suffixed, 4);
    chk("page4 keeps suffix", n > 0 && !strcmp(out4, "plants_anim/PuffShroom/Idle__part004.png@hue50"));
    n = page_format(out, sizeof(out), plainpage, 0);
    chk("plain page unaffected", n > 0 && !strcmp(out, "plants_anim/PuffShroom/Idle__part000.png"));

    /* 彩色变体页 */
    page_format(out, sizeof(out), suffixed, 0);
    int v = key_variant(out, plain, sizeof(plain));
    chk("colour page variant==2", v == 2);
    chk("colour page strips to real file", !strcmp(plain, "plants_anim/PuffShroom/Idle__part000.png"));

    /* 灰卡：page_key 在已有 @hue50 的键尾再挂 @gray */
    page_format(out, sizeof(out), suffixed, 0);
    page_key(key, sizeof(key), out, 1);
    chk("grey key is hue+suffix", !strcmp(key, "plants_anim/PuffShroom/Idle__part000.png@hue50@gray"));
    v = key_variant(key, plain, sizeof(plain));
    chk("grey variant==3", v == 3);
    chk("grey strips to same file", !strcmp(plain, "plants_anim/PuffShroom/Idle__part000.png"));

    /* 母本与辣椒必须是两个不同的缓存键，否则红绿互相污染 */
    page_format(out, sizeof(out), plainpage, 0);
    page_format(out4, sizeof(out4), suffixed, 0);
    chk("mother != jala key", strcmp(out, out4) != 0);

    /* 普通页仍为 0 */
    v = key_variant(out, plain, sizeof(plain));
    chk("plain variant==0", v == 0);

    return fails ? 1 : 0;
}
"""


class TestPageKeyChain(unittest.TestCase):
    """把源码里的三个函数原样抠出来编译，锁「后缀保留 -> 剥离 -> 变体位」整条链。"""

    @classmethod
    def setUpClass(cls):
        cc = os.environ.get("CC") or shutil.which("cc") or shutil.which("gcc")
        if not cc:
            raise unittest.SkipTest("no C compiler")
        cache = read(CACHE_C)
        pf = extract_block(cache, "static int page_format(char *out,size_t capacity", "page_format")
        pk = extract_block(cache, "static void page_key(char *out, size_t n", "page_key")
        kh = extract_block(cache, "static uint32_t key_hash(const char *key)", "key_hash")
        kv = extract_block(cache, "static int key_variant(const char *key, char *buf", "key_variant")
        from string import Template
        src = Template(PROBE_TMPL).substitute(
            KEY_HASH=kh, PAGE_KEY=pk, PAGE_FORMAT=pf, KEY_VARIANT=kv)

        cls.tmp = tempfile.mkdtemp()
        f = Path(cls.tmp) / "probe_chain.c"
        f.write_text(src, encoding="utf-8")
        exe = Path(cls.tmp) / "probe_chain"
        build = subprocess.run([cc, "-std=c11", "-O0", "-w", str(f), "-o", str(exe)],
                               capture_output=True, text=True)
        if build.returncode != 0:
            raise AssertionError("chain probe build failed:\n" + build.stderr[:2000])
        cls.run_proc = subprocess.run([str(exe)], capture_output=True, text=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def test_probe_passes(self):
        self.assertEqual(self.run_proc.returncode, 0, self.run_proc.stdout)

    def test_all_chain_assertions_ok(self):
        out = self.run_proc.stdout
        for tag in ("page0 keeps suffix",
                    "page4 keeps suffix",
                    "plain page unaffected",
                    "colour page variant==2",
                    "colour page strips to real file",
                    "grey key is hue+suffix",
                    "grey variant==3",
                    "grey strips to same file",
                    "mother != jala key",
                    "plain variant==0"):
            self.assertIn(tag + " " * 1, out)
            line = [l for l in out.splitlines() if l.startswith(tag)]
            self.assertTrue(line and line[0].rstrip().endswith("ok"), out)


if __name__ == "__main__":
    unittest.main()
