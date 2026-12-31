"""v159：两种火豌豆拆分回归。

用户 2026-11-09 报：「火豌豆其实有两种，目前被混淆了，一种是向日葵女王
发射的火豌豆，还有一种是普通豌豆经过火焰时变成的火豌豆……把向日葵女王
用的是一种，剩下豌豆燃烧，用的是另一种。」

拆分口径（弹种 / 动画 / 命中附带效果三线同时拆开）：
  FirePea  (idx 38) 向日葵女王追踪弹 -> FirePeaS.res 橙红核心 -> S_FIRE_PEA_QUEEN
  FirePeaS (idx 14) 豌豆点燃产物     -> FirePea.res  金心葵花籽 -> S_FIRE_PEA
  命中附带效果按 v171 维护者口径分化（v159 的「只有 FirePeaS 挂燃烧」已作废）：
  FirePeaS 燃烧 40dps/3s + 命中点 1.25 格内 30 点二次伤害；
  FirePea  燃烧 30dps/3s + 同格其它僵尸吃 30% 直伤。

v196（2026-11-10）：维护者实机核对「火豌豆有两种，一种是向日葵的，一种是
普通火豌豆，两种贴图用反了（仅仅贴图反了，别的没反）」，于是把两套**美术**
的归属对调（FirePea.res <-> FirePeaS.res 的产出文件），弹种名 / 下标 /
伤害 / 命中效果全部不变。下面第一段是 v159 的行为口径，第二段是 v196 的
美术口径，两者不要混为一谈。

⚠ 别按 .res 名字把美术改回去：原作注册表里名字与美术是**交叉**的 ——
`TowerDefensePlantQueenSunFlowerFireComponentDefinition.res` 的
projectileName = "FirePea"、`FirePea.tres` 的 projectileScene 也指向
FirePea/FirePea.tscn，但实机女王打出来是**橙红圆核**。维护者 2026-11-10
二次确认「女王 = 橙红圆核」，以观感为准（详见 tools/bake_fire_effects.py）。

验证两层：
  1) 静态锁：源码锚点、素材注册、烘焙元数据，防止被改回混淆状态；
  2) 真编译探针：从**部署后的源码文本**按锚点抽出判定函数与映射表，
     拼成自包含 C 程序用 gcc 编译运行，断言实际行为（不是复制一份逻辑）。
"""
import json
import os
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT

SRC = ROOT / 'native/src'
ASSETS = ROOT / 'native/assets/game'
RENDER_H = SRC / 'rendering/render.h'
RENDER_C = SRC / 'rendering/render.c'
BATTLE_RENDER = SRC / 'battle/battle_render.c'
PC_C = SRC / 'battle/battle_projectile_change.c'
PC_H = SRC / 'battle/battle_projectile_change.h'
BATTLE_C = SRC / 'battle/battle.c'
TD_PLANT_H = SRC / 'orig/td_plant.h'
CMAKELISTS = ROOT / 'native/CMakeLists.txt'
BAKE = ROOT / 'tools/bake_fire_effects.py'


def read(p):
    return p.read_text(encoding='utf-8')


def block(src, start, end):
    """从源码按字符串锚点抽一整块，失败直接抛断言。"""
    i = src.find(start)
    assert i >= 0, '找不到锚点: ' + start[:60]
    j = src.find(end, i + len(start))
    assert j >= 0, '找不到块尾: ' + start[:60]
    return src[i:j + len(end)]


def png_size(p):
    with open(p, 'rb') as f:
        head = f.read(24)
    if head[:8] != b'\x89PNG\r\n\x1a\n':
        return None
    return struct.unpack('>II', head[16:24])


class FirePeaSplitSource(unittest.TestCase):
    """静态锁：混淆点必须全部消失，两条链路必须各自独立。"""

    def test_render_selects_art_by_exact_name(self):
        s = read(BATTLE_RENDER)
        self.assertIn('!strcmp(name, "FirePea") || !strcmp(name, "FirePeaS")', s,
                      '必须按整名判定，不能再用宽泛 strstr 混画')
        self.assertIn('!strstr(name, "IceFire")', s)
        self.assertIn('static int fire_pea_art_sprite(const char *name)', s)
        self.assertIn('spr(fire_pea_art_sprite(pj->name))', s,
                      '绘制处必须按弹种选精灵，不能写死 S_FIRE_PEA')
        self.assertNotIn('Sprite *sp = spr(S_FIRE_PEA);', s)

    def test_queen_art_is_a_distinct_sprite(self):
        self.assertIn('S_FIRE_PEA_QUEEN', read(RENDER_H))
        c = read(RENDER_C)
        self.assertIn('[S_FIRE_PEA_QUEEN] = { "app0:assets/game/fire_pea_queen.png", 25 }', c)
        self.assertIn('[S_FIRE_PEA] = { "app0:assets/game/fire_pea.png", 25 }', c)
        self.assertIn('FILE assets/game/fire_pea_queen.png', read(CMAKELISTS))

    def test_ignition_target_is_fire_pea_s(self):
        s = read(PC_C)
        self.assertIn('{ "Pea",     "FirePeaS" }', s,
                      '普通豌豆点燃后必须落到后一种火豌豆')
        self.assertNotIn('{ "Pea",     "FirePea" }', s)
        self.assertIn('{ "FirePeaS",   40.0f, 0, 1 }', s,
                      '点燃产物要有 40 伤害 + fire 标记')
        self.assertIn('{ "SnowPea", "Pea"', s, '寒冰豌豆烤化规则不能丢')

    def test_burn_split_follows_v171(self):
        """v159 曾要求「燃烧只给 FirePeaS」；v171 维护者口径改成两种火豌豆
        都挂燃烧，只是燃烧 DPS 与溅射规则不同。这里锁 v171/v235 的分化，
        别再按 v159 的「只给一种」写法断言（那样会误报）。

        v235（2026-11-12）：维护者要求点燃火豌豆「增加 10 点灼烧伤害，灼烧
        两次」→ 直击目标按整名分叉成两个参数化调用：
          FirePea  10dps × BURN_TIME_SEC(3s)   = 30（v216 不变）
          FirePeaS 10dps × FIREPEAS_BURN_SEC(2s) = 20（两个 1s 结算点）
        """
        s = read(BATTLE_C)
        # 两种都算火豌豆（但必须是整名比较，IceFirePea 不算）
        self.assertIn('return !strcmp(n, "FirePeaS") || !strcmp(n, "FirePea");', s)
        # 女王靠整名分叉；两条燃烧调用各自参数化（v235 起不再是三元表达式）
        self.assertIn('int queen = !strcmp(name, "FirePea");', s)
        self.assertIn('zombie_apply_burn_vals(hit, FIREPEA_BURN_DPS, BURN_TIME_SEC);', s)
        self.assertIn('zombie_apply_burn_vals(hit, FIREPEAS_BURN_DPS, FIREPEAS_BURN_SEC);', s)
        self.assertIn('#define FIREPEAS_BURN_DPS     10.0f', s)
        self.assertIn('#define FIREPEAS_BURN_SEC      2.0f', s)
        # 溅射规则分化：女王同格 30% 直伤，点燃弹 1.25 格固定 30 点
        self.assertIn('damage_zombie(z, queen ? b->dmg * FIRE_PEA_SPLASH_SCALE', s)
        self.assertIn(': FIREPEAS_SPLASH_DMG);', s)
        # 完整梯子/铁门吸收烧灼与溅射这条不能丢
        self.assertIn('if (zombie_absorbs_pea_fire(hit)) return;', s)

    def test_docs_and_baker_follow_the_split(self):
        self.assertIn('v159', read(PC_H))
        b = read(BAKE)
        # v196：两套美术的 .res 归属已对调（行为线不动），静态锁跟着走。
        self.assertIn("PEA_RES = 'Asset/Config/Projectile/Pea/Sprite/FirePea/FirePea.res'", b)
        self.assertIn("PEA_QUEEN_RES = 'Asset/Config/Projectile/Pea/Sprite/FirePeaS/FirePeaS.res'", b)
        self.assertIn("'pea': bake_pea(pck, atlas, manifest),", b)
        self.assertIn("'pea_queen': bake_pea(pck, atlas, manifest, PEA_QUEEN_RES,", b)
        self.assertIn('def bake_pea(pck, atlas, manifest, res=PEA_RES,', b)


class FirePeaSplitAssets(unittest.TestCase):
    """两套素材都必须是 25 帧 / 12fps 的独立 PNG，来源互不串用。"""

    def test_two_distinct_strips(self):
        meta = json.loads(read(ASSETS / 'fire_fx_meta.json'))
        self.assertIn('pea', meta)
        self.assertIn('pea_queen', meta)
        p, q = meta['pea'], meta['pea_queen']
        self.assertEqual(png_size(ASSETS / p['file']), (25 * p['cell_w'], p['cell_h']))
        self.assertEqual(png_size(ASSETS / q['file']), (25 * q['cell_w'], q['cell_h']))
        self.assertEqual((p['frames'], p['fps'], p['cell_w'], p['cell_h']),
                         (25, 12.0, 118, 44))
        self.assertEqual((q['frames'], q['fps'], q['cell_w'], q['cell_h']),
                         (25, 12.0, 112, 44))
        # v196：美术归属对调 —— 点燃产物取 FirePea.res，女王弹取 FirePeaS.res。
        self.assertIn('FirePea/FirePea.res', p['source'])
        self.assertIn('FirePeaS/FirePeaS.res', q['source'])
        self.assertNotEqual(p['file'], q['file'])


class FirePeaSplitProbe(unittest.TestCase):
    """从真实源码抽函数/表编译运行：验证行为，而不是复述常量。"""

    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_probe(self):
        rb = read(BATTLE_RENDER)
        pc = read(PC_C)
        bc = read(BATTLE_C)

        parts = {
            'uses': block(rb, 'static int projectile_uses_fire_pea_art(', '\n}'),
            'sprite': block(rb, 'static int fire_pea_art_sprite(', '\n}'),
            'rules': block(pc, 'static const PcRule PC_RULES_FIRE[] = {', '\n};'),
            'ptype_of': block(pc, 'static int pc_ptype_of(', '\n}'),
            'targets': block(pc, 'static const PcTarget PC_TARGETS[] = {', '\n};'),
            'target_of': block(pc, 'static const PcTarget *pc_target_of(', '\n}'),
            'is_burn': block(bc, 'static int projectile_is_fire_pea(', '\n}'),
        }

        # 弹种名表按 td_plant.h 的真实顺序生成，保证 14/38 下标与线上一致。
        td = read(TD_PLANT_H)
        tb = block(td, 'static const TowerDefenseProjectileRow TD_PROJECTILES[] = {', '\n};')
        names = re.findall(r'^\s*\{\s*"([^"]*)"', tb, re.M)
        self.assertGreater(len(names), 38)
        self.assertEqual(names[14], 'FirePeaS')
        self.assertEqual(names[38], 'FirePea')
        rows = ',\n'.join('    { "%s" }' % n for n in names)

        c_src = r'''/* 由 test_fire_pea_split_v159.py 从部署后源码抽块生成，勿手改。 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define S_FIRE_PEA       101
#define S_FIRE_PEA_QUEEN 202

typedef struct { const char *name; } ProjRow;
static const ProjRow TD_PROJECTILES[] = {
__ROWS__
};
#define TD_PROJECTILE_COUNT ((int)(sizeof(TD_PROJECTILES)/sizeof(TD_PROJECTILES[0])))

typedef struct { int ptype; } Bullet;
typedef struct { const char *src; const char *dst; } PcRule;
typedef struct { const char *name; float base_dmg; int frozen; int fire; } PcTarget;

__USES__

__SPRITE__

__RULES__
#define PC_RULE_FIRE_COUNT ((int)(sizeof(PC_RULES_FIRE)/sizeof(PC_RULES_FIRE[0])))

__PTYPE_OF__

__TARGETS__
#define PC_TARGET_COUNT ((int)(sizeof(PC_TARGETS)/sizeof(PC_TARGETS[0])))

__TARGET_OF__

__IS_BURN__

int main(void) {
    /* 1) 只有两种火豌豆走真素材；冰焰/超级/普通豌豆都排除 */
    assert(projectile_uses_fire_pea_art("FirePea") == 1);
    assert(projectile_uses_fire_pea_art("FirePeaS") == 1);
    assert(projectile_uses_fire_pea_art("IceFirePea") == 0);
    assert(projectile_uses_fire_pea_art("MegaFirePea") == 0);
    assert(projectile_uses_fire_pea_art("Pea") == 0);
    assert(projectile_uses_fire_pea_art(NULL) == 0);

    /* 2) 女王弹与点燃弹必须落在不同精灵 */
    assert(fire_pea_art_sprite("FirePea") == S_FIRE_PEA_QUEEN);
    assert(fire_pea_art_sprite("FirePeaS") == S_FIRE_PEA);
    assert(fire_pea_art_sprite("FirePea") != fire_pea_art_sprite("FirePeaS"));

    int queen = pc_ptype_of("FirePea");
    int ignited = pc_ptype_of("FirePeaS");
    assert(queen > 0 && ignited > 0 && queen != ignited);

    /* 3) 点火表：Pea -> FirePeaS，绝不能回到女王那个弹种 */
    assert(PC_RULE_FIRE_COUNT == 2);
    assert(!strcmp(PC_RULES_FIRE[0].src, "Pea"));
    assert(!strcmp(PC_RULES_FIRE[0].dst, "FirePeaS"));
    assert(pc_ptype_of(PC_RULES_FIRE[0].dst) == ignited);
    assert(pc_ptype_of(PC_RULES_FIRE[0].dst) != queen);
    assert(!strcmp(PC_RULES_FIRE[1].dst, "Pea"));

    /* 4) 点燃产物有 40 伤害 + fire 标记 */
    const PcTarget *t = pc_target_of(PC_RULES_FIRE[0].dst);
    assert(t != NULL);
    assert(t->base_dmg == 40.0f && t->fire == 1 && t->frozen == 0);

    /* 5) 两种火豌豆都算火豌豆（v171 口径）；IceFirePea / 普通豌豆不算 */
    Bullet b;
    b.ptype = ignited; assert(projectile_is_fire_pea(&b) == 1);
    b.ptype = queen;   assert(projectile_is_fire_pea(&b) == 1);
    b.ptype = pc_ptype_of("IceFirePea"); assert(projectile_is_fire_pea(&b) == 0);
    b.ptype = 0;       assert(projectile_is_fire_pea(&b) == 0);
    assert(projectile_is_fire_pea(NULL) == 0);

    printf("PASS v159 fire pea split queen_ptype=%d ignited_ptype=%d queen_spr=%d ignited_spr=%d\n",
           queen, ignited, S_FIRE_PEA_QUEEN, S_FIRE_PEA);
    return 0;
}
'''
        for key, token in (('uses', '__USES__'), ('sprite', '__SPRITE__'),
                           ('rules', '__RULES__'), ('ptype_of', '__PTYPE_OF__'),
                           ('targets', '__TARGETS__'), ('target_of', '__TARGET_OF__'),
                           ('is_burn', '__IS_BURN__')):
            c_src = c_src.replace(token, parts[key])
        c_src = c_src.replace('__ROWS__', rows)

        with tempfile.TemporaryDirectory(prefix='pvz-firepea-v159-') as tmp:
            c_path = Path(tmp) / 'probe.c'
            exe = Path(tmp) / 'probe'
            c_path.write_text(c_src, encoding='utf-8')
            cc = os.environ.get('CC', 'cc')
            cp = subprocess.run([cc, '-std=c11', '-O1', '-w', str(c_path),
                                 '-o', str(exe)], capture_output=True, text=True)
            self.assertEqual(cp.returncode, 0, 'gcc 编译失败:\n' + cp.stderr)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0,
                             '探针断言失败:\n' + run.stdout + run.stderr)
            self.assertIn('PASS v159 fire pea split', run.stdout)


if __name__ == '__main__':
    unittest.main()
