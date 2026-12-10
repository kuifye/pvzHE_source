#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_packet_map.py — 生成「变体僵尸 -> 基础僵尸 + 装饰层」映射表 (td_packet.h)。

依赖 variant_map.py 的解析结果，产出两种东西：
  native/src/orig/td_packet.h        C 表 + 查找 helper（供文档/调试/其他系统用）
  native/src/orig/td_packet.h.json   给 compose_plant_zombies.py / bake 用的配方

数据来源
--------
1) TowerDefensePacketConfig（pck 的 /Packet/*.res）
     saveKey         = 变体名（如 ZombieNormalCone）
     characterConfig -> TowerDefenseZombieNormal.tres（**基础僵尸**配置）
     initArmor       = ['Cone']  -> 挂哪套护甲
2) 名字后缀：ZombieNormalPeaShooter = ZombieNormal + PeaShooter（植物头装饰）

用法
  python3 gen_packet_map.py [--out native/src/orig/td_packet.h]
"""
import os
import re
import sys
import json
import argparse

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pck_tool import Pck
import godot_res4
import variant_map

ROOT = os.path.dirname(HERE)
DEFAULT_PCK = os.path.join(ROOT, 'PVZ_Hybrid', '植物大战僵尸杂交重制版',
                           '植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
DEFAULT_OUT = os.path.join(ROOT, 'native', 'src', 'orig', 'td_packet.h')
DEFAULT_TD_ZOMBIE = os.path.join(ROOT, 'native', 'src', 'orig', 'td_zombie.h')
DEFAULT_ANIME_OUT = os.path.join(ROOT, 'work', 'anime_out')

KIND_ID = {'none': 0, 'self': 1, 'armor': 2, 'plant': 3, 'base': 4}


def collect_packets(pck):
    """返回 {saveKey: {'base': 基础僵尸名, 'armor': [护甲名...]}}，只收 base != 自己的变体。"""
    out = {}
    pkts = [e for e in pck.entries
            if '/Packet/' in e['path'] and e['path'].endswith('.res') and 'gameplay' in e['path']]
    for e in pkts:
        try:
            raw = pck.read(e)
            pr = godot_res4.Parser(raw)
            pr.open()
            _rt, props = pr.read_main()
            sk = props.get('saveKey')
            if not sk or not sk.startswith('Zombie'):
                continue
            cc = props.get('characterConfig')
            base = None
            if isinstance(cc, dict) and '__external_index__' in cc:
                idx = cc['__external_index__']
                if idx < len(pr.ext_resources):
                    p = pr.ext_resources[idx]['path']
                    m = re.search(r'/(TowerDefense[A-Za-z0-9]+)\.tres$', p)
                    if m:
                        base = m.group(1)[len('TowerDefense'):]
            if not base or base == sk:
                continue
            arm = props.get('initArmor') or []
            if not isinstance(arm, (list, tuple)):
                arm = []
            out[sk] = {'base': base, 'armor': [str(a) for a in arm]}
        except Exception:
            pass
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pck', default=DEFAULT_PCK)
    ap.add_argument('--out', default=DEFAULT_OUT)
    ap.add_argument('--td-zombie', default=DEFAULT_TD_ZOMBIE)
    ap.add_argument('--anime-out', default=DEFAULT_ANIME_OUT)
    args = ap.parse_args()

    names = variant_map.read_zombie_names(args.td_zombie)
    zd, pd = variant_map.scan_manifests(args.anime_out)
    pck = Pck(args.pck)
    pkts = collect_packets(pck)
    print('[packet] pck 里的变体 packet: %d 个' % len(pkts))
    print('[packet] anime_out 已抽取：僵尸 %d / 植物 %d' % (len(zd), len(pd)))

    recipes = variant_map.resolve_all(names, zd, pd, pkts)

    # compose_plant_zombies.py 跑过之后，植物头变体在 anime_out 里已经有自己的目录，
    # 会被识别成「独立动画」。这里把 manifest 里的 decor 信息读回来，
    # 让表里仍然能看出它是「基础僵尸 + 植物头」合成出来的，而不是原生动画。
    for v, r in recipes.items():
        if r['kind'] != 'self':
            continue
        mp = os.path.join(args.anime_out, r['folder'], 'manifest.json')
        if not os.path.isfile(mp):
            continue
        try:
            j = json.load(open(mp, encoding='utf-8'))
        except Exception:
            continue
        dec = j.get('decor') or {}
        if dec.get('kind') == 'plant':
            r['kind'] = 'plant'
            r['base'] = dec.get('base', r['base'])
            r['plant'] = dec.get('plant', '')
            r['plant_head'] = dec.get('plant_head', '')
            r['note'] = 'composed: %s + %s' % (r['base'], r['plant'])

    # 校验：packet 说挂了护甲，但基础僵尸的动画里**没有**对应预置图层时，
    # 运行时就没有护甲条可叠（原作是靠 ArmorVisualComponent 另外挂 PNG，
    # 本移植暂未导入那套 PNG）。这类降级成「直接复用本体」，避免画不出来还
    # 白占一条 ZSPR 记录。
    armor_avail = {}
    for d in zd.values():
        mp = os.path.join(args.anime_out, d, 'manifest.json')
        if not os.path.isfile(mp):
            continue
        try:
            j = json.load(open(mp, encoding='utf-8'))
        except Exception:
            continue
        armor_avail[d] = set((j.get('armor_strips') or {}).keys())
    downgraded = []
    for v, r in recipes.items():
        if r['kind'] != 'armor':
            continue
        if r['armor'] not in armor_avail.get(r['folder'], set()):
            r['note'] = 'packet.initArmor=%s，但 %s 动画里无 anim_%s 图层，降级复用本体' % (
                r['armor'].upper(), r['base'], r['armor'])
            r['kind'] = 'base'
            r['armor'] = ''
            downgraded.append(v)
    if downgraded:
        print('\n[armor] 降级为「复用本体」：%s' % sorted(downgraded))

    for line in variant_map.summary(recipes):
        print(line)

    rows = [(v, r) for v, r in recipes.items()
            if r['kind'] in ('armor', 'plant', 'base')]
    rows.sort(key=lambda x: (KIND_ID[x[1]['kind']], x[0]))

    print('\n[armor] 护甲装饰（运行时叠加，护甲碎了就不画）：')
    for v, r in rows:
        if r['kind'] == 'armor':
            print('   %-30s <- %-26s + %s' % (v, r['base'], r['armor'].upper()))
    print('\n[plant] 植物头装饰（烘焙期合成）：')
    n = 0
    for v, r in rows:
        if r['kind'] == 'plant':
            n += 1
            print('   %-32s <- %-24s + %s' % (v, r['base'], r['plant']))
    print('   （共 %d 种）' % n)
    print('\n[base] 复用本体（换色/换皮变体）：')
    for v, r in rows:
        if r['kind'] == 'base':
            print('   %-32s -> %s' % (v, r['base']))
    none = [v for v, r in recipes.items() if r['kind'] == 'none']
    print('\n[none] 仍无资源：%d 种 %s' % (len(none), sorted(none)))

    L = []
    A = L.append
    A('/* td_packet.h — 自动生成，勿手改（tools/gen_packet_map.py）')
    A(' *')
    A(' * 杂交版的「变体僵尸」不是独立角色，而是 基础僵尸 body + Packet 装饰层：')
    A(' *   - 护甲装饰：TowerDefensePacketConfig.initArmor = [\'Cone\']')
    A(' *     基础僵尸动画里带预置图层 anim_cone/anim_bucket/anim_screendoor/axe，')
    A(' *     提取时单独成条（<Base>_<Clip>__armor_cone.png），运行时按同帧号叠加，')
    A(' *     护甲被打掉后停止绘制。')
    A(' *   - 植物头装饰：变体名 = 基础僵尸名 + 植物名（ZombieNormalPeaShooter）。')
    A(' *     原作是 Sprite 场景里挂一个 Head 子节点播植物动画；本移植在烘焙期')
    A(' *     把植物头贴到「无头身体」上（见 tools/compose_plant_zombies.py）。')
    A(' *   - 换色/换皮变体（黑皮、红眼）没有独立资源，直接复用基础僵尸精灵条。')
    A(' *')
    A(' * 本表同时是运行时的权威数据：bake_zombie_sprites.py 读 .json 决定')
    A(' * 每个类型用哪个精灵条、要不要叠加护甲层。')
    A(' */')
    A('#ifndef TD_PACKET_H')
    A('#define TD_PACKET_H')
    A('')
    A('/* 变体的装饰方式 */')
    A('#define TD_PK_NONE   0   /* 无可用资源 */')
    A('#define TD_PK_SELF   1   /* 自带独立动画 */')
    A('#define TD_PK_ARMOR  2   /* 基础 body + 护甲层（运行时叠加） */')
    A('#define TD_PK_PLANT  3   /* 基础 body + 植物头（烘焙期合成） */')
    A('#define TD_PK_BASE   4   /* 直接复用基础僵尸的精灵条 */')
    A('')
    A('typedef struct {')
    A('\tconst char   *variant;  /* 变体僵尸名 */')
    A('\tconst char   *base;     /* 基础僵尸名（用它的 body 精灵条） */')
    A('\tconst char   *armor;    /* 护甲条后缀：cone/bucket/screendoor/axe，空串 = 无 */')
    A('\tconst char   *plant;    /* 植物头来源目录名，空串 = 无 */')
    A('\tunsigned char kind;     /* TD_PK_* */')
    A('} TowerDefensePacketDef;')
    A('')
    A('static const TowerDefensePacketDef TD_PACKET_DEFS[] = {')
    for v, r in sorted(recipes.items()):
        A('\t{ "%s", "%s", "%s", "%s", %d },'
          % (v, r['base'] or '', r['armor'] or '', r['plant'] or '', KIND_ID[r['kind']]))
    A('};')
    A('')
    A('#define TD_PACKET_COUNT ((int)(sizeof(TD_PACKET_DEFS)/sizeof(TD_PACKET_DEFS[0])))')
    A('')
    A('/* 返回该僵尸的 packet 定义；表里没有则返回 NULL。 */')
    A('static inline const TowerDefensePacketDef *td_packet_of(const char *name)')
    A('{')
    A('\tint i;')
    A('\tif (!name) return 0;')
    A('\tfor (i = 0; i < TD_PACKET_COUNT; i++)')
    A('\t\tif (strcmp(TD_PACKET_DEFS[i].variant, name) == 0) return &TD_PACKET_DEFS[i];')
    A('\treturn 0;')
    A('}')
    A('')
    A('#endif /* TD_PACKET_H */')

    out = os.path.abspath(args.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, 'w', encoding='utf-8', newline='\r\n') as f:
        f.write('\n'.join(L) + '\n')
    print('\n[packet] 写出 %s（%d 条）' % (out, len(recipes)))

    jout = out + '.json'
    json.dump(recipes, open(jout, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('[packet] 写出 %s' % jout)


if __name__ == '__main__':
    sys.exit(main())
