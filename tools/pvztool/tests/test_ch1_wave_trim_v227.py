"""v227：第一章 4 个长关压缩（维护者 2026-11-12 选方案 A）。

原话：「第一章哪些关卡有15关以上的，我认为需要压缩一下，不过到底怎么压缩
可以先商量一下」→ 拍板 A：压到 14~15 波、删纯重复波，不合并波、不砍关卡。

⚠ 之前对话里说的「4 个 20/21 波长关」是误记：`td_levels_data.h` 里第一章
  最长就是 Level1_15 的 18 波，另三个长关 L1_8 / L1_12 / L1_14 都是 15 波；
  20 / 21 波是第 3 章以后的常见波数。本测试把这个事实一起锁住，免得后人
  照着错误数字去改表。

落地方式沿用 v212 `Level1_5` 的**运行期覆盖**：`td_levels_data.h` 是生成表
（头注释「勿手改」，`tools/gen_levels.py` 已停用），所以覆盖层只存「原波表
索引」，spawn 数组仍指向原表、零拷贝；原表一个字节都不改。

v233 变更：`Level1_8` 已被维护者要求「直接手改源表砍到 9 波并逐波重排出怪」
（见 `test_l1_3_tuning_v233.TestL1_8TuningV233`），因此从本覆盖表摘出。
本文件现在只守护 `Level1_12 / Level1_14 / Level1_15` 三关。
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest
from collections import Counter
from pathlib import Path

from pvztool.paths import ROOT

CC = os.environ.get('CC', 'cc')

SRC = ROOT / 'native/src'
WAVE_C = SRC / 'battle/battle_wave.c'
OVERRIDE_H = SRC / 'battle/battle_level_override.h'
LEVELS_H = SRC / 'orig/td_levels_data.h'
GEN_PY = ROOT / 'tools/gen_levels.py'

# level -> (原波数, 压缩后波数, flagWaveInterval)
# v233：Level1_8 已从运行期裁剪表摘出（维护者要求直接手改源表砍到 9 波，
#       见 test_l1_3_tuning_v233.TestL1_8TuningV233），故不在此表中。
EXPECT = {
    'Level1_12': (15, 14, 7),
    'Level1_14': (15, 14, 7),
    'Level1_15': (18, 15, 10),
}

# 每关被删掉的原波号（1-based），删波理由写在被测源码的注释里
DELETED = {
    'Level1_12': [10],
    'Level1_14': [12],
    'Level1_15': [2, 11, 12],
}


def read(p):
    return Path(p).read_text(encoding='utf-8')


def strip_comments(s):
    return re.sub(r'/\*.*?\*/|//[^\n]*', '', s, flags=re.S)


def level_block(text, level):
    i = text.find('/* ---- Ch1 ' + level)
    assert i >= 0, '找不到关卡块 ' + level
    j = text.find('/* ---- Ch', i + 10)
    return text[i:j if j > 0 else len(text)]


def wave_keys(block):
    arr = re.search(r'static const TowerDefenseLevelWaveConfig \w+_WAVES\[\] = \{(.*?)\n\};',
                    block, re.S)
    assert arr, '找不到 _WAVES 数组'
    return re.findall(r'\{\s*(\w+_W\d+)\s*,', arr.group(1))


def wave_multisets(level):
    """把每波出怪折算成 {僵尸名: 数量}，用来判定「纯重复波」。"""
    block = level_block(read(LEVELS_H), level)
    sp = dict(re.findall(
        r'static const TowerDefenseLevelSpawnConfig (\w+_W\d+)\[\] = \{(.*?)\};',
        block, re.S))
    out = []
    for key in wave_keys(block):
        c = Counter()
        for z, _line, n in re.findall(r'\{\s*"(\w+)"\s*,\s*(-?\d+)\s*,\s*(\d+)\s*\}', sp[key]):
            c[z] += int(n)
        out.append(c)
    return out


def dist(a, b):
    """两波出怪配置的 L1 距离（只看种类与数量，不看 spawn 顺序）。"""
    return sum(abs(a.get(k, 0) - b.get(k, 0)) for k in set(a) | set(b))


def keep_tables(text):
    out = {}
    for suffix, body in re.findall(r'g_ch1_keep_(1_\d+)\[\]\s*=\s*\{(.*?)\};', text, re.S):
        out['Level' + suffix] = [int(x) for x in re.findall(r'\d+', strip_comments(body))]
    return out


def trim_rows(text):
    body = re.search(r'static const Ch1WaveTrim g_ch1_trims\[\] = \{(.*?)\n\};', text, re.S)
    assert body, '找不到 g_ch1_trims'
    return re.findall(r'\{\s*"(Level1_\d+)"\s*,\s*(\w+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',
                      body.group(1))


def fn_body(text, signature):
    i = text.find(signature)
    assert i >= 0, '找不到函数 ' + signature
    open_at = text.index('{', i)
    depth = 0
    for k in range(open_at, len(text)):
        if text[k] == '{':
            depth += 1
        elif text[k] == '}':
            depth -= 1
            if depth == 0:
                return text[i:k + 1]
    raise AssertionError(signature + ' 花括号没配平')


class Ch1WaveTrimV227(unittest.TestCase):

    def test_01_ch1_has_no_20_or_21_wave_level(self):
        """纠正历史误记：第一章最长 18 波，压根没有 20/21 波的关卡。"""
        text = read(LEVELS_H)
        counts = {}
        for level in [m for m in re.findall(r'/\* ---- (Ch1 Level1_\d+) :', text)]:
            name = level.split()[1]
            counts[name] = len(wave_keys(level_block(text, name)))
        self.assertEqual(len(counts), 15, '第一章应有 15 关')
        self.assertEqual(max(counts.values()), 18, '第一章最长关应是 Level1_15 = 18 波')
        self.assertNotIn(20, counts.values())
        self.assertNotIn(21, counts.values())

    def test_02_generated_table_untouched(self):
        """原表波数一个数都没改，且生成器保持停用。"""
        text = read(LEVELS_H)
        self.assertIn('自动生成，勿手改', text[:300])
        for level, (origin, _new, _flag) in EXPECT.items():
            self.assertEqual(len(wave_keys(level_block(text, level))), origin,
                             level + ' 原表波数被改了')
        self.assertIn('已停用批量关卡生成', read(GEN_PY),
                      'gen_levels.py 不能重新启用，否则手工调整会被覆盖')

    def test_03_trim_rows_match_plan(self):
        rows = trim_rows(read(WAVE_C))
        self.assertEqual(len(rows), 3, '只覆盖 3 个长关（L1_8 已在 v233 摘出）')
        got = {name: (int(n), int(flag)) for name, _arr, n, flag in rows}
        for level, (_origin, new, flag) in EXPECT.items():
            self.assertIn(level, got)
            self.assertEqual(got[level], (new, flag), level + ' 波数 / 旗帜间隔不符')

    def test_04_l10_not_overridden(self):
        """L1_10 只有 14 波且是传送带关，本来就在目标区间，别动它。"""
        rows = dict((name, arr) for name, arr, _n, _f in trim_rows(read(WAVE_C)))
        self.assertNotIn('Level1_10', rows)
        self.assertNotIn('Level1_5', rows, 'L1_5 走 v212 整表替换，不进索引裁剪表')

    def test_05_keep_indices_are_valid(self):
        tables = keep_tables(read(WAVE_C))
        self.assertEqual(set(tables), set(EXPECT))
        for level, keep in tables.items():
            origin, new, _flag = EXPECT[level]
            self.assertEqual(len(keep), new, level + ' keep 表长度 != 新波数')
            self.assertEqual(keep, sorted(set(keep)), level + ' 索引必须严格递增且不重复')
            self.assertGreaterEqual(keep[0], 0)
            self.assertLess(max(keep), origin, level + ' 索引越出原表')
            self.assertEqual(keep[-1], origin - 1, level + ' 终波必须保留')

    def test_06_keep_matches_deleted_waves(self):
        tables = keep_tables(read(WAVE_C))
        for level, keep in tables.items():
            origin = EXPECT[level][0]
            deleted = sorted(set(range(origin)) - set(keep))
            self.assertEqual([i + 1 for i in deleted], DELETED[level],
                             level + ' 实际删掉的波与方案不一致')

    def test_07_flag_step_keeps_original_rhythm(self):
        """三关 14 波整除 7；L1_15 照抄原值 10，末波由 hold_final 负责。"""
        rows = {name: (int(n), int(flag))
                for name, _arr, n, flag in trim_rows(read(WAVE_C))}
        for level in ('Level1_12', 'Level1_14'):
            new, flag = rows[level]
            self.assertEqual(flag, 7, level + ' 旗帜间隔照抄原值 7')
            self.assertEqual(new % flag, 0, level + ' 末波应同时是旗帜波')
        self.assertEqual(rows['Level1_15'][1], 10,
                         'L1_15 必须照抄 10；改成 5 会凭空多插两面旗')
        self.assertIn('hold_final = (world->wave_idx + 1 >= wm->waveCount);',
                      read(WAVE_C), '末波字幕靠 hold_final，不要求整除')

    def test_08_deleted_waves_are_pure_or_near_duplicates(self):
        """被删的波都能在保留波里找到几乎一样的替代，强度曲线不塌。"""
        tables = keep_tables(read(WAVE_C))
        for level, keep in tables.items():
            w = wave_multisets(level)
            for idx in sorted(set(range(EXPECT[level][0])) - set(keep)):
                nearest = min(dist(w[idx], w[j]) for j in keep)
                self.assertLessEqual(nearest, 5,
                                     '%s W%d 不是重复/近重复波（最小距离 %d）' %
                                     (level, idx + 1, nearest))
        # 两条「完全相同」的硬证据（L1_8 已在 v233 摘出本表，不再参与）
        w15 = wave_multisets('Level1_15')
        self.assertEqual(w15[1], w15[0], 'L1_15 W2 应与 W1 完全相同')
        self.assertEqual(w15[10], w15[7], 'L1_15 W11 应与 W8 完全相同')

    def test_09_final_wave_is_strongest_or_kept(self):
        """删波不能把终波削掉：四关终波都还在，且是原表最后一波。"""
        tables = keep_tables(read(WAVE_C))
        for level, keep in tables.items():
            self.assertIn(EXPECT[level][0] - 1, keep)
            self.assertGreater(sum(wave_multisets(level)[keep[-1]].values()), 0)

    def test_10_compressed_counts_in_target_range(self):
        for _o, new, _flag in EXPECT.values():
            self.assertTrue(14 <= new <= 15, '方案 A 的目标区间是 14~15 波')

    def test_11_manager_rebuilds_from_source_table(self):
        body = fn_body(read(WAVE_C), 'static const TowerDefenseLevelWaveManagerConfig *level_wave_manager_base(')
        for anchor in ('g_ch1_trim_wave[n++] = src->wave[idx];',
                       'g_ch1_trim_wm = *src;',
                       'g_ch1_trim_wm.wave = g_ch1_trim_wave;',
                       'g_ch1_trim_wm.waveCount = n;',
                       'g_ch1_trim_wm.flagWaveInterval = (float)t->flag_step;'):
            self.assertIn(anchor, body, '覆盖层少了 ' + anchor)

    def test_12_manager_falls_back_on_bad_index(self):
        body = fn_body(read(WAVE_C), 'static const TowerDefenseLevelWaveManagerConfig *level_wave_manager_base(')
        self.assertIn('idx >= 0 && idx < src->waveCount', body, '索引越界保护')
        self.assertIn('if (n == t->count)', body, '索引表失效时必须整关回落原表')
        self.assertIn('return &lv->waveManager;', body)

    def test_13_v212_l15_override_still_first(self):
        body = fn_body(read(WAVE_C), 'static const TowerDefenseLevelWaveManagerConfig *level_wave_manager_base(')
        i = body.find('return &g_l15_wm;')
        j = body.find('ch1_wave_trim(lv->name)')
        self.assertGreater(i, -1, 'v212 的 Level1_5 整表替换不能丢')
        self.assertGreater(j, i, 'L1_5 必须优先于第一章索引裁剪')

    def test_14_all_wave_readers_go_through_override(self):
        """v212 头注释的硬约束：读波数 / 遍历波表一律走 level_wave_manager()。"""
        readers = ('battle/battle_wave.c', 'battle/battle_world.c',
                   'battle/battle_render.c', 'battle/battle_entry_preview.c',
                   'battle/battle_checkpoint.c')
        for rel in readers:
            self.assertIn('level_wave_manager(', read(SRC / rel),
                          rel + ' 漏了覆盖层，会出现「按旧波数出怪、按新波数判胜」')
        # 除 battle_wave.c 的生存模式外，不允许任何文件直接读 waveManager.waveCount
        for p in (SRC / 'battle').glob('*.c'):
            if p.name == 'battle_wave.c':
                continue
            self.assertNotIn('->waveManager.waveCount', read(p),
                             p.name + ' 直接读了原始波数')

    def test_15_override_header_documents_both_kinds(self):
        text = read(OVERRIDE_H)
        self.assertIn('v227', text)
        self.assertIn('原波表索引裁剪', text)
        self.assertIn('Level1_5 + 第一章 4 个长关', text)


    @unittest.skipUnless(shutil.which(CC), 'C compiler unavailable')
    def test_16_runtime_trim_probe(self):
        """真编译探针：把覆盖层原样抠出来编译运行，验证裁剪顺序 / 回落 / L1_5 优先。"""
        text = read(WAVE_C)
        start = text.index('typedef struct {\n    const char *name;\n    const unsigned char *keep;')
        fn = fn_body(text, 'static const TowerDefenseLevelWaveManagerConfig *level_wave_manager_base(')
        seg = text[start:text.index(fn) + len(fn)]
        c_src = r'''
#include <stdio.h>
#include <string.h>

typedef struct { const char *zombie; int line; int num; } TowerDefenseLevelSpawnConfig;
typedef struct {
    const TowerDefenseLevelSpawnConfig *spawn;
    int spawnCount;
    const int *dynamicPlantfood;
} TowerDefenseLevelWaveConfig;
typedef struct {
    const char *flagZombie;
    float flagWaveInterval;
    float maxNextWaveHealthPercentage, minNextWaveHealthPercentage;
    float beginCol, spawnColStart, spawnColEnd;
    const TowerDefenseLevelWaveConfig *wave;
    int waveCount;
} TowerDefenseLevelWaveManagerConfig;
typedef struct {
    const char *name;
    TowerDefenseLevelWaveManagerConfig waveManager;
} TowerDefenseLevelConfig;
static const TowerDefenseLevelWaveManagerConfig g_l15_wm = { 0 };
#ifndef WAVE_SPAWN_LINE_FROZEN
#define WAVE_SPAWN_LINE_FROZEN (-2)
#endif

/* 这些在真实工程里是各头文件的 static inline；探针自带一套最简类型，
 * 不能 include 那几个头（它们要求完整 TowerDefenseLevelConfig / Game），
 * 所以在这里给同签名空桩：一律走「非排山倒海 / 非雾夜 / 非挑战 / 不追加
 * 冻结波」的直路，让探针只对 v227 的索引裁剪本身负责。 */
static int level_is_paishan_daohai(const TowerDefenseLevelConfig *lv) { (void)lv; return 0; }
static int battle_night_fog_intro(const TowerDefenseLevelConfig *lv) { (void)lv; return 0; }
static int battle_night_has_frozen_arrivals(const TowerDefenseLevelConfig *lv) { (void)lv; return 0; }
static int battle_night_wave_growth(int count, int wave, int total) {
    (void)count; (void)wave; (void)total; return 0;
}
static int chb_is_challenge(const char *n) { (void)n; return 0; }
static int chb_dst_waves(int n) { return n; }
static int chb_halve(int n) { return n; }
static int chb_d12_thin(const char *name, int n) { (void)name; return n; }
static int chb_extra_thin(const char *name, int n) { (void)name; return n; }
static int chb_src_wave_of(int i, int n_src, int n_dst) { (void)n_src; (void)n_dst; return i; }
''' + seg + r'''

/* spawnCount 当作「原波号」的标记：裁剪后逐项应等于 keep[i]+1。 */
static const TowerDefenseLevelWaveManagerConfig *level_wave_manager(
        const TowerDefenseLevelConfig *lv) { return level_wave_manager_base(lv); }

static int check(const char *name, int origin, int expect_n, int expect_flag,
                 const unsigned char *keep) {
    TowerDefenseLevelWaveConfig w[24];
    TowerDefenseLevelConfig lv;
    for (int i = 0; i < origin; i++) {
        w[i].spawn = 0; w[i].spawnCount = i + 1; w[i].dynamicPlantfood = 0;
    }
    memset(&lv, 0, sizeof(lv));
    lv.name = name;
    lv.waveManager.wave = w;
    lv.waveManager.waveCount = origin;
    lv.waveManager.flagWaveInterval = 7.0f;
    lv.waveManager.spawnColStart = 12.5f;
    lv.waveManager.spawnColEnd = 33.0f;
    const TowerDefenseLevelWaveManagerConfig *wm = level_wave_manager(&lv);
    if (!wm || wm->waveCount != expect_n) return 1;
    if ((int)wm->flagWaveInterval != expect_flag) return 2;
    for (int i = 0; i < expect_n; i++)
        if (wm->wave[i].spawnCount != keep[i] + 1) return 3;
    /* 其余字段（旗子 / 血量阈值 / 出怪列）必须逐项照抄原表 */
    if (wm->spawnColStart != 12.5f || wm->spawnColEnd != 33.0f) return 4;
    return 0;
}

int main(void) {
    if (check("Level1_12", 15, 14,  7, g_ch1_keep_1_12)) return 12;
    if (check("Level1_14", 15, 14,  7, g_ch1_keep_1_14)) return 13;
    if (check("Level1_15", 18, 15, 10, g_ch1_keep_1_15)) return 14;

    /* 普通关 / 未登记的关：原样返回，波数不变 */
    TowerDefenseLevelWaveConfig w[6];
    TowerDefenseLevelConfig lv;
    for (int i = 0; i < 6; i++) { w[i].spawn = 0; w[i].spawnCount = i + 1; w[i].dynamicPlantfood = 0; }
    memset(&lv, 0, sizeof(lv));
    lv.name = "Level2_4";
    lv.waveManager.wave = w; lv.waveManager.waveCount = 6;
    lv.waveManager.flagWaveInterval = 7.0f;
    if (level_wave_manager(&lv) != &lv.waveManager) return 15;
    if (level_wave_manager(NULL) != NULL) return 16;

    /* v212 的 L1_5 整表替换优先于索引裁剪 */
    lv.name = "Level1_5";
    if (level_wave_manager(&lv) != &g_l15_wm) return 17;

    /* 原表被改短 / 索引越界 -> 整关回落原表，绝不发错位波 */
    lv.name = "Level1_12";
    lv.waveManager.waveCount = 5;
    const TowerDefenseLevelWaveManagerConfig *wm = level_wave_manager(&lv);
    if (wm != &lv.waveManager || wm->waveCount != 5) return 18;

    printf("PASS v227 ch1 trim runtime\n");
    return 0;
}
'''
        with tempfile.TemporaryDirectory(prefix='pvz-v227-') as tmp:
            c_path = Path(tmp) / 'probe.c'
            exe = Path(tmp) / 'probe'
            c_path.write_text(c_src, encoding='utf-8')
            cp = subprocess.run([CC, '-std=c11', '-O1', '-w', str(c_path), '-o', str(exe)],
                                capture_output=True, text=True)
            self.assertEqual(cp.returncode, 0, 'gcc 编译失败:\n' + cp.stderr)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0,
                             '探针断言失败（退出码 %d）:\n%s%s' %
                             (run.returncode, run.stdout, run.stderr))
            self.assertIn('PASS v227 ch1 trim runtime', run.stdout)


if __name__ == '__main__':
    unittest.main()
