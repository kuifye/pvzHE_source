#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_vase_levels_original.py —— 生成「原版 PVZ 一代砸罐子 9 关 + 无尽」数据表。

权威数据源（不是杂交版 pck）：
  pvz原版、杂交版github代码参考/ports/native_ports/projects/PVZ-XPLAT-main/
  src/Lawn/Challenge.cpp :: Challenge::ScaryPotterPopulate()
  case GAMEMODE_SCARY_POTTER_1..9 + case GAMEMODE_SCARY_POTTER_ENDLESS

原版规则映射到本移植版的口径：
  * ScaryPotterDontPlaceInCol(N)  -> 该关可用的格位集合（9 列 x 5 行）
  * ScaryPotterPlacePot(SEED/ZOMBIE/SUN, ..., count) -> 内容多重集
  * ScaryPotterChangePotType(LEAF, 2) -> 2 个植物明牌罐壳，其余问号
  * 原版每次进关用 TodPickFromWeightedGridArray 随机选格；本移植版
    vase_init_level() 在 shuffle=1 时对「格位 / 壳 / 内容」三个列表独立
    洗牌，语义等价，所以数据表只给集合、不固定配对。
  * 原版 L6 有 44 罐，排除前 2 列后 9x5 场地只剩 35 格：按列号从右往左
    补回被排除列的格位，保证每罐一个独立格（vase_put 同格不叠罐）。
  * v287：第 10 关「破罐者·无尽」（GAMEMODE_SCARY_POTTER_ENDLESS）。
    35 罐（19 个种子罐 + 1 个阳光罐 + 15 个僵尸罐），其中阳光罐 SCARYPOT_SUN
    只有 ENDLESS 有；原版运行时
    aNumExtraGargantuars = ClampInt(mSurvivalStage / 10, 0, 8) 会把
    「普通僵尸罐」等量换成「巨人僵尸罐」，本表存的是 stage=0 的基底配方，
    换罐由 vase_init_level() 按 world->vase_stage 现算（见表内宏）。

名字映射（原版 SeedType/ZombieType -> 本移植版 TD_PLANTS/TD_ZOMBIE_DEFS）：
  SEED_PEASHOOTER      -> PlantPeaShooterSingle（PlantPeaShooter 在杂交版是双发）
  SEED_LEFTPEATER      -> PlantSplitPea（裂荚/双向射手，移植版无独立反向豌豆）
  ZOMBIE_PAIL          -> ZombieNormalBucket（铁桶普通僵尸）
  其余同名直连。

用法：python3 tools/gen_vase_levels_original.py --out native/src/orig/td_vase_levels.h
"""
import argparse
import io
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
XPLAT = (ROOT / 'pvz原版、杂交版github代码参考' / 'ports' / 'native_ports' /
         'projects' / 'PVZ-XPLAT-main' / 'src' / 'Lawn' / 'Challenge.cpp')
ORIG = ROOT / 'native' / 'src' / 'orig'

GRID_COLS, GRID_ROWS = 9, 5
VASE_SHELL_NORMAL = 0
VASE_SHELL_PLANT = 1
VASE_PACKET_SUN = -1000          # 阳光罐哨兵值，远离合法僵尸索引区间
VASE_ENDLESS_LEVEL = 10          # 无尽关在表里的关号 / 下标+1
VASE_ENDLESS_POTS = 35           # 原版 ENDLESS 恒定 35 罐（排除前 2 列后正好 35 格）
VASE_ENDLESS_EXTRA_CAP = 8       # ClampInt(stage/10, 0, 8)

SEED_MAP = {
    'SEED_PEASHOOTER': 'PlantPeaShooterSingle',
    'SEED_SNOWPEA': 'PlantSnowPea',
    'SEED_SQUASH': 'PlantSquash',
    'SEED_LEFTPEATER': 'PlantSplitPea',
    'SEED_WALLNUT': 'PlantWallnut',
    'SEED_POTATOMINE': 'PlantPotatoMine',
    'SEED_HYPNOSHROOM': 'PlantHypnoShroom',
    'SEED_PUFFSHROOM': 'PlantPuffShroom',
    'SEED_PUMPKINSHELL': 'PlantPumpkin',
    'SEED_MAGNETSHROOM': 'PlantMagnetsShroom',
    'SEED_TALLNUT': 'PlantTallnut',
    'SEED_THREEPEATER': 'PlantThreePeater',
    'SEED_TORCHWOOD': 'PlantTorchwood',
    'SEED_SPIKEWEED': 'PlantCaltrop',
    'SEED_PLANTERN': 'PlantPlantern',
}
ZOMBIE_MAP = {
    'ZOMBIE_NORMAL': 'ZombieNormal',
    'ZOMBIE_PAIL': 'ZombieNormalBucket',
    'ZOMBIE_JACK_IN_THE_BOX': 'ZombieJackbox',
    'ZOMBIE_FOOTBALL': 'ZombieFootball',
    'ZOMBIE_DANCER': 'ZombieDancer',
    'ZOMBIE_POLEVAULTER': 'ZombiePolevaulter',
    'ZOMBIE_POGO': 'ZombiePogo',
    'ZOMBIE_GARGANTUAR': 'ZombieGargantuar',
}


def table_names(path, array):
    src = io.open(path, encoding='utf-8').read()
    m = re.search(r'static const \w+ ' + array + r'\[\] = \{(.*?)\n\};', src, re.S)
    if not m:
        raise SystemExit('array not found: %s in %s' % (array, path))
    return [x.group(1) for x in re.finditer(r'^\s*\{\s*"([^"]+)",', m.group(1), re.M)]


def load_indices():
    plants = table_names(ORIG / 'td_plant.h', 'TD_PLANTS')
    zombies = table_names(ORIG / 'td_zombie.h', 'TD_ZOMBIE_DEFS')
    pi = {n: i + 1 for i, n in enumerate(plants)}
    zi = {n: -(i + 1) for i, n in enumerate(zombies)}
    for k, v in SEED_MAP.items():
        if v not in pi:
            raise SystemExit('plant missing: %s -> %s' % (k, v))
    for k, v in ZOMBIE_MAP.items():
        if v not in zi:
            raise SystemExit('zombie missing: %s -> %s' % (k, v))
    return pi, zi


def parse_recipes(pi, zi):
    src = XPLAT.read_text(encoding='utf-8', errors='replace')
    start = src.index('case GAMEMODE_SCARY_POTTER_1:')
    # 一直取到 ScaryPotterPopulate() 末尾的 mScaryPotterPots 赋值，
    # 这样 case GAMEMODE_SCARY_POTTER_ENDLESS 也在范围内。
    end = src.index('mScaryPotterPots = ScaryPotterCountPots();', start)
    parts = re.split(r'case GAMEMODE_SCARY_POTTER_(\d+|ENDLESS):', src[start:end])
    out = []
    for i in range(1, len(parts) - 1, 2):
        tok, body = parts[i], parts[i + 1]
        endless = (tok == 'ENDLESS')
        lvl = VASE_ENDLESS_LEVEL if endless else int(tok)
        blocked = [int(x) for x in re.findall(r'ScaryPotterDontPlaceInCol\((\d+)', body)]
        contents = []
        for m in re.finditer(
                r'ScaryPotterPlacePot\(\s*SCARYPOT_(\w+)\s*,\s*(ZOMBIE_\w+)\s*,\s*(SEED_\w+)\s*,\s*(\d+)',
                body):
            kind, zname, sname, cnt = m.group(1), m.group(2), m.group(3), int(m.group(4))
            if kind == 'SUN':
                # 原版阳光罐：开罐掉 1~3 个阳光币（mSunCount = Rand(3)+1），
                # 数量在 vase_init_level() 里按场景 RNG 现算存进 Vase.sun_count。
                contents += [VASE_PACKET_SUN] * cnt
            elif kind == 'SEED':
                contents += [pi[SEED_MAP[sname]]] * cnt
            elif kind == 'ZOMBIE':
                contents += [zi[ZOMBIE_MAP[zname]]] * cnt
            else:
                raise SystemExit('unsupported pot kind %s in L%d' % (kind, lvl))
        leaf = sum(int(x[1]) for x in re.findall(
            r'ScaryPotterChangePotType\(GRIDITEM_STATE_SCARY_POT_(\w+),\s*(\d+)\)', body)
            if x[0] == 'LEAF')
        out.append({
            'level': lvl, 'name': 'Vase_Orig%d' % lvl,
            'label': '破罐者·无尽' if endless else '破罐者 %d' % lvl,
            'endless': endless, 'blocked': blocked,
            'contents': contents, 'leaf': leaf,
        })
    if len(out) != 10:
        raise SystemExit('expected 10 levels (1..9 + ENDLESS), got %d' % len(out))
    e = out[-1]
    if not e['endless'] or len(e['contents']) != VASE_ENDLESS_POTS:
        raise SystemExit('ENDLESS recipe looks wrong: %d pots' % len(e['contents']))
    if e['contents'].count(VASE_PACKET_SUN) != 1:
        raise SystemExit('ENDLESS must have exactly 1 sun pot')
    if e['blocked'] != [0, 1]:
        raise SystemExit('ENDLESS must exclude cols 0,1, got %r' % e['blocked'])
    return out


def positions(blocked, n):
    avail = [(c, r) for c in range(GRID_COLS) for r in range(GRID_ROWS)
             if c not in blocked]
    if len(avail) < n:
        extra = [(c, r) for c in sorted(blocked, reverse=True)
                 for r in range(GRID_ROWS)]
        avail += extra[:n - len(avail)]
    if len(avail) < n:
        raise SystemExit('not enough cells: need %d have %d' % (n, len(avail)))
    return avail[:n]


HEADER = '''/* td_vase_levels.h —— 原版 PVZ 一代「砸罐子 / Vasebreaker」9 关 + 无尽数据表
 *
 * 生成工具：tools/gen_vase_levels_original.py（勿手改）
 * 权威数据源：pvz原版、杂交版github代码参考/ports/native_ports/projects/
 *   PVZ-XPLAT-main/src/Lawn/Challenge.cpp :: ScaryPotterPopulate()
 *   case GAMEMODE_SCARY_POTTER_1..9 + case GAMEMODE_SCARY_POTTER_ENDLESS
 *   + ScaryPotterPlacePot / ScaryPotterDontPlaceInCol /
 *   ScaryPotterChangePotType(LEAF, 2)
 *
 * 与旧杂交版 40 关表的差异：
 *   - 前 9 关是原版 9 关，第 10 关是原版「破罐者·无尽」（v287 补）
 *   - 不再有 WAVE 型 unsupported 关（旧第 15 关幸运罐子）
 *   - 内容改为一代植物 / 僵尸；每关 2 个「叶」明牌罐，其余问号罐
 *   - 罐位按原版排除列后随机：本表给「格位集合 + 内容多重集 + 壳集合」，
 *     运行时 vase_init_level() 的 shuffle=1 对三列表独立洗牌，等价于
 *     原版 TodPickFromWeightedGridArray 的随机选格
 *   - 原版 L6 有 44 罐，9x5 场地排除前 2 列后只剩 35 格，按列号从右往左
 *     补回被排除列的格位，保证每罐独立一格（vase_put 同格不叠罐）
 *   - 阳光罐 SCARYPOT_SUN 只在原版 ENDLESS 出现：前 9 关没有，
 *     第 10 关 1 个（开罐掉 1~3 个阳光币，数量由运行时 RNG 现算）
 *   - 无尽关的 aNumExtraGargantuars = ClampInt(mSurvivalStage/10, 0, 8)：
 *     本表存 stage=0 的基底配方，运行时按 world->vase_stage 把等量
 *     「普通僵尸罐」换成「巨人僵尸罐」，总罐数恒 35（见下表宏）
 *
 * 名字映射的已知近似：
 *   SEED_PEASHOOTER -> PlantPeaShooterSingle（杂交版 PlantPeaShooter 是双发）
 *   SEED_LEFTPEATER -> PlantSplitPea（裂荚射手，移植版无独立反向豌豆射手）
 *   ZOMBIE_PAIL     -> ZombieNormalBucket（铁桶普通僵尸）
 *
 * VaseSpawn.packet 编码（与旧表一致）：
 *   > 0  植物，索引 = packet-1 指向 TD_PLANTS
 *   < 0  僵尸，索引 = -packet-1 指向 TD_ZOMBIE_DEFS（VASE_PACKET_SUN 除外）
 *     0  空罐（本表不产生）
 *   VASE_PACKET_SUN  阳光罐，开罐掉 1~3 个阳光币
 */
#ifndef TD_VASE_LEVELS_H
#define TD_VASE_LEVELS_H
#include "td_level.h"

/* 罐壳：0=普通问号罐 1=植物明牌罐(叶) 2=僵尸明牌罐 */
#define VASE_SHELL_NORMAL 0
#define VASE_SHELL_PLANT  1
#define VASE_SHELL_ZOMBIE 2

typedef struct {
\tshort packet;          /* 内容：见文件头编码说明 */
\tunsigned char type;    /* VASE_SHELL_* */
\tunsigned char col;     /* 1-based 列 */
\tunsigned char row;     /* 1-based 行 */
} VaseSpawn;

/* 开局预置物件。原版 10 关都没有 PreSpawn，保留结构供 battle_vase.c 使用。 */
typedef struct {
\tshort plant;
\tunsigned char col;
\tunsigned char row;
\tconst char *name;
} VasePreplant;

typedef struct {
\tconst char *name;
\tconst char *label;
\tconst char *map;
\tint   number;
\tint   mower_use;
\tint   shuffle;
\tint   unsupported;
\tint   vase_count;
\tconst VaseSpawn *vases;
\tint   pre_count;
\tconst VasePreplant *pre;
\t/* v287：无尽关标记。前 9 行沿用 11 字段的位置初始化器，
\t * 末尾这个字段由 C 自动补 0；只有第 10 行显式写 1。 */
\tint   endless;
} VaseLevelData;

'''

# 动态值来自 TD_ZOMBIE_DEFS 的真实下标，由 render() 填进表里。
ENDLESS_MACROS = '''
/* v287 阳光罐哨兵值。取 -1000 是因为 Vase.packet 的负数是
 * 「-索引-1 指向 TD_ZOMBIE_DEFS」，而僵尸表远不到 999 项，
 * 不会和真僵尸撞号；battle_vase.c / draw_vase_content() 都先判它。 */
#define VASE_PACKET_SUN ({sun})

/* 原版 ENDLESS 的波次强度公式：extra = ClampInt(mSurvivalStage/10, 0, 8)，
 * 每多 1 个 extra 就把一个「普通僵尸罐」换成「巨人僵尸罐」，
 * 普通 8-extra / 巨人 1+extra，总罐数恒 35。
 * 这两个 packet 值由生成器按 TD_ZOMBIE_DEFS 下标现算，别手改。 */
#define VASE_ENDLESS_PACKET_NORMAL  ({normal})
#define VASE_ENDLESS_PACKET_GARG    ({garg})
#define VASE_ENDLESS_EXTRA_CAP      {cap}

'''

CONFIG_TMPL = '''\t{{ 0, 0x1F, 0x1F, "{name}", "FrontlawnNight", "Cerebraw", "GeneralPlant",
\t  {{ 0, 300.0000f, 12.0000f, 50.0000f, "Land" }},
\t  {{ "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 }} }},
'''


def render(recipes, zi):
    s = [HEADER]
    s.append(ENDLESS_MACROS.format(
        sun=VASE_PACKET_SUN, normal=zi['ZombieNormal'],
        garg=zi['ZombieGargantuar'], cap=VASE_ENDLESS_EXTRA_CAP))
    for k, rc in enumerate(recipes):
        n = len(rc['contents'])
        pos = positions(rc['blocked'], n)
        assert len(set(pos)) == n, 'duplicate cell in L%d' % rc['level']
        shells = [VASE_SHELL_PLANT] * rc['leaf'] + [VASE_SHELL_NORMAL] * (n - rc['leaf'])
        s.append('/* [%d] %s | %d 罐 | 排除列 %s | 明牌 x%d */\n' %
                 (k, rc['label'], n, rc['blocked'], rc['leaf']))
        s.append('static const VaseSpawn VL_%02d[] = {\n' % k)
        for i in range(n):
            c, r = pos[i]
            if i % 4 == 0:
                s.append('\t')
            s.append('{ %d, %d, %d, %d },' % (rc['contents'][i], shells[i], c + 1, r + 1))
            s.append('\n' if i % 4 == 3 or i == n - 1 else ' ')
        s.append('};\n')
    s.append('\nstatic const VaseLevelData VASE_LEVELS[] = {\n')
    for k, rc in enumerate(recipes):
        # 前 9 行保持 11 字段（endless 由 C 补 0），只有无尽行显式写 1，
        # 这样 v287 之前 9 关的数据一个字节都没动。
        tail = ', 1 ' if rc['endless'] else ' '
        s.append('\t{ "%s", "%s", "FrontlawnNight", %d, 0, 1, 0, %d, VL_%02d, 0, 0%s},\n' %
                 (rc['name'], rc['label'], rc['level'], len(rc['contents']), k, tail))
    s.append('};\n')
    s.append('#define VASE_LEVEL_COUNT ((int)(sizeof(VASE_LEVELS)/sizeof(VASE_LEVELS[0])))\n\n')
    s.append('/* 关卡配置：没有波次，只有地图 / 起始阳光；罐子由 vase_init_level() 铺。\n'
             ' * 无尽关没有终局：清完一轮由 vase_next_stage() 原地换阵。 */\n')
    s.append('static const TowerDefenseLevelConfig VASE_LEVEL_CONFIGS[] = {\n')
    for rc in recipes:
        s.append(CONFIG_TMPL.format(name=rc['name']))
    s.append('};\n')
    s.append('#define VASE_LEVEL_CONFIG_COUNT \\\n'
             '    ((int)(sizeof(VASE_LEVEL_CONFIGS)/sizeof(VASE_LEVEL_CONFIGS[0])))\n\n'
             '#endif /* TD_VASE_LEVELS_H */\n')
    return ''.join(s)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', type=Path, required=True)
    a = ap.parse_args()
    pi, zi = load_indices()
    recipes = parse_recipes(pi, zi)
    text = render(recipes, zi)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_bytes(text.encode('utf-8'))
    print('wrote', a.out, len(text), 'bytes')
    for k, rc in enumerate(recipes):
        print('  L%-2d %-10s %2d pots  plants=%2d zombies=%2d sun=%d  blocked=%s endless=%d' %
              (rc['level'], rc['label'], len(rc['contents']),
               sum(1 for x in rc['contents'] if x > 0),
               sum(1 for x in rc['contents'] if x < 0 and x != VASE_PACKET_SUN),
               sum(1 for x in rc['contents'] if x == VASE_PACKET_SUN),
               rc['blocked'], rc['endless']))
    print('total pots', sum(len(r['contents']) for r in recipes))


if __name__ == '__main__':
    main()
