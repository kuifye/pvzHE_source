#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从 work/plant_full.json 生成「植物高度」数据表。

背景
----
撑杆跳僵尸（Polevaulter）跳不过高坚果，跳跳僵尸（Pogo）碰到高坚果要
掉杆，这两条在原作里是同一个判据。

原版 PvZ1 反编译（reverse_engineering/另一个杂交版本逆向参考/
杂交版逐行diff/逐函数diff/00525dc0_Zombie_UpdateZombiePolevaulter.diff）

    Plant* aPlant = FindPlantTarget(ZombieAttackType_ATTACKTYPE_VAULT);
    if (aPlant && (aPlant->mSeedType == SeedType_SEED_TALLNUT ||
                   aPlant->mSeedType == SeedType_SEED_GIANT_WALLNUT) &&
        !mBoard->GetLadderAt(aPlant->mPlantCol, aPlant->mRow)) {
        mApp->PlayFoley(FoleyType_FOLEY_BONK);
        aJumpEnds = 1;
        mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20,
                             mRenderOrder + 1,
                             ParticleEffect_PARTICLE_TALL_NUT_BLOCK);
        mZombieHeight = ZombieHeight_HEIGHT_FALLING;
        mPosX = aPlant->mX;
        mPosY -= 30.0f;
    }

PvZ1 只硬编码了 Tallnut / GiantWallnut 两种 seed。杂交版是 Godot 重写、
植物表扩到 179 株，改用**数值化的角色高度**判定：

    TowerDefenseZombiePolevaulter.IsTallJumpBlocker(candidate)
      -> candidate.instance.height >= CHARACTER_HEIGHT.TALL

**同一个 height 字段还决定「子弹打不打得到」**（2026-11-08 新增用途）：

    TowerDefenseProjectile.CanHitCharacter():
      if (checkHeight && projectileHeight > tdChar.instance.height) return false;
    TowerDefenseCharacter.ProjectileLaunchBand = min(2, (int)instance.height);

FireComponentDefinition.checkHeight 默认 true，普通射手（僵尸豌豆射手等）
发射高度带 = NORMAL(2)，所以 NORMAL 高度的豌豆会从 LOW/GROUND 矮植物
（花盆 / 小喷菇 / 地刺 / 睡莲 / 土豆雷 …）头顶飞过、打不到它们。
所以这里必须保持**与原作枚举一致的数值**，否则高度判定全错。

数据
----
work/plant_full.json 的 height 字段（pck 内 .res 覆盖值 + C# 字段初值，
由 tools/merge_plant_data.py 产出）。实测分布（TowerDefenseEnum.CHARACTER_HEIGHT）：

    0 (GROUND)   2 株（PlantChomperPot / PlantPotSpike）
    1 (LOW)     57 株（地刺 / 睡莲 / 花盆 / 小喷菇 / 土豆雷 …）
    3 (TALL)    13 株（高坚果 / 高冰果 / 冰炬高坚果 / 汉堡 / 海坚果 …）
    未声明     282 株 —— 取 C# 默认 NORMAL(2)

没有植物显式取 2（NORMAL），但未声明的 282 株默认就是 NORMAL(2)；
所以 >= TALL 与 == TALL 结果一致；仍按原作写 >=。

用法
----
    python3 tools/gen_plant_height.py             # 写 native/src/orig/td_plant_height.h
    python3 tools/gen_plant_height.py --dry-run   # 只报告
"""
import argparse
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_JSON = os.path.join(ROOT, 'work', 'plant_full.json')
OUT_H = os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant_height.h')

# TowerDefenseEnum.CHARACTER_HEIGHT（TowerDefenseCharacterConfig.height 的类型）
# 必须与原作数值一一对应，CanHitCharacter 直接比较这个 int。
H_GROUND, H_LOW, H_NORMAL, H_TALL = 0, 1, 2, 3

# 手工追加株：只存在于 native/src/orig/td_plant.h（v246 小喷菇丛 / v267 盛水陶盆
# 这两株用户点名的自制植物），在 work/plant_full.json 里查不到，collect() 拿不到
# 它们的高度。不在这里登记的后果：pb_plant_height() 回落到 NORMAL(2)，敌方
# **直线弹**就会打到本该属于矮植物的它们（v338 用户反馈：小喷菇丛会被僵尸子弹
# 打，普通小喷菇不会）。
MANUAL_HEIGHTS = {
    # 一格三株的小喷菇丛，与母本 PlantPuffShroom 同高（LOW=1）
    "PlantPuffShroomCluster": H_LOW,
    # 盛水陶盆，与 PlantPot 同高（LOW=1）
    "PlantWaterPot": H_LOW,
    # 辣椒小喷菇（小喷菇色相变体，矮株）
    "PlantJalaPuffShroom": H_LOW,
    # v380 成长咖啡豆（复制升值豆的手工株）：其他豆类（SunBean/HypnoBean/…）
    # 都没在 json 里声明 height、一律按默认 NORMAL 处理，这里保持一致。
    "PlantGrowCoffeebean": H_NORMAL,
}


def collect(path):
    with open(path, encoding='utf-8') as f:
        data = json.load(f)
    rows = {}
    for name, cfg in data.items():
        if not isinstance(cfg, dict):
            continue
        h = cfg.get('height')
        if h is None:
            continue
        rows[name] = int(h)
    return rows


def render(rows):
    out = []
    out.append('/* 自动生成，勿手改 —— tools/gen_plant_height.py')
    out.append(' * 来源：work/plant_full.json 的 height 字段')
    out.append(' *       （pck 内 Character Config 目录 .res 覆盖值 + C# 字段初值）')
    out.append(' *')
    out.append(' * 原作判据（两种用途，共用同一套 height 值）：')
    out.append(' *   1) TowerDefenseZombiePolevaulter.IsTallJumpBlocker')
    out.append(' *        -> candidate.instance.height >= CHARACTER_HEIGHT.TALL')
    out.append(' *      撑杆跳跳不过、跳跳僵尸要掉杆的「高植物」就是 height >= TALL 这类。')
    out.append(' *   2) TowerDefenseProjectile.CanHitCharacter')
    out.append(' *        -> checkHeight && projectileHeight > target.instance.height')
    out.append(' *      projectileHeight = min(2, 射手高度)，普通射手 = NORMAL(2)，')
    out.append(' *      所以豌豆打不到 LOW/GROUND 的矮植物（花盆 / 小喷菇 / 地刺…）。')
    out.append(' * PvZ1 硬编码 Tallnut / GiantWallnut 两种 seed，杂交版植物扩到 179 株，')
    out.append(' * 改成按高度数值判定，新增高植物只要重跑本脚本。')
    out.append(' *')
    out.append(' * 表外植物取默认 NORMAL(2) —— 未声明 height 的 282 株都是普通高度。')
    out.append(' * 注意：数值必须与 TowerDefenseEnum.CHARACTER_HEIGHT 一致')
    out.append(' *       （GROUND=0, LOW=1, NORMAL=2, TALL=3）。')
    out.append(' */')
    out.append('#ifndef TD_PLANT_HEIGHT_H')
    out.append('#define TD_PLANT_HEIGHT_H')
    out.append('')
    out.append('#include <string.h>')
    out.append('')
    out.append('/* TowerDefenseEnum.CHARACTER_HEIGHT */')
    out.append('#define TD_HEIGHT_GROUND %d' % H_GROUND)
    out.append('#define TD_HEIGHT_LOW    %d' % H_LOW)
    out.append('#define TD_HEIGHT_NORMAL %d' % H_NORMAL)
    out.append('#define TD_HEIGHT_TALL   %d' % H_TALL)
    out.append('')
    out.append('typedef struct { const char *name; int height; } TdPlantHeightRow;')
    out.append('')
    out.append('static const TdPlantHeightRow TD_PLANT_HEIGHT[] = {')
    for name in sorted(rows):
        out.append('\t{ %-32s %d },' % ('"' + name + '",', rows[name]))
    out.append('};')
    out.append('#define TD_PLANT_HEIGHT_COUNT \\')
    out.append('\t((int)(sizeof(TD_PLANT_HEIGHT) / sizeof(TD_PLANT_HEIGHT[0])))')
    out.append('')
    out.append('/* 查植物高度；表外返回 NORMAL（C# 字段默认值）。 */')
    out.append('static inline int td_plant_height(const char *name) {')
    out.append('\tif (!name) return TD_HEIGHT_NORMAL;')
    out.append('\tfor (int i = 0; i < TD_PLANT_HEIGHT_COUNT; ++i)')
    out.append('\t\tif (!strcmp(TD_PLANT_HEIGHT[i].name, name))')
    out.append('\t\t\treturn TD_PLANT_HEIGHT[i].height;')
    out.append('\treturn TD_HEIGHT_NORMAL;')
    out.append('}')
    out.append('')
    out.append('/* 高植物：撑杆跳跳不过 / 跳跳僵尸掉杆 / 投石车要抬高抛物线。 */')
    out.append('static inline int td_plant_is_tall(const char *name) {')
    out.append('\treturn td_plant_height(name) >= TD_HEIGHT_TALL;')
    out.append('}')
    out.append('')
    out.append('#endif /* TD_PLANT_HEIGHT_H */')
    return '\n'.join(out) + '\n'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    rows = collect(SRC_JSON)
    rows.update(MANUAL_HEIGHTS)
    tall = sorted(n for n, h in rows.items() if h >= H_TALL)
    print('plants with explicit height: %d (tall=%d, manual=%d)'
          % (len(rows), len(tall), len(MANUAL_HEIGHTS)))
    for n in tall:
        print('  TALL %s' % n)
    if args.dry_run:
        return 0
    os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
    with open(OUT_H, 'w', encoding='utf-8', newline='\n') as f:
        f.write(render(rows))
    print('written: %s' % OUT_H)
    return 0


if __name__ == '__main__':
    sys.exit(main())
