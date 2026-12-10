#!/usr/bin/env python3
"""从 pck 官方的 AudioResource.json（逻辑名 -> uid 注册表）生成音效引用表。

注册表是游戏内 AudioPlay("名字") 的唯一权威名单，共 124 条。
库里实际是 163 个音频文件：其中 39 个是「编号变体」（SplatNormal0/1/2、
CrazyDaveLong1/2/3、Sun0..3 等），另有 3 个名字与原作写法不同。

本脚本把这 124 个逻辑名解析到实际文件，输出 sfx_table.json：
  { "SplatNormal": {"files": ["SplatNormal0", ...], "mode": "random"}, ... }

mode=single  只有一个文件
mode=random  多个变体，播放时随机挑一个（原作就是 AudioStreamRandomizer）
"""
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REG = os.path.join(ROOT, 'work/pck_extract/Asset/Config/Audio/AudioResource.json')
SRC = os.path.join(ROOT, 'assets-src/audio')
OUT = os.path.join(SRC, 'sfx_table.json')

# 原作写法与 pck 内资源名不一致的三处
ALIAS = {
    'ExplosionFirework': 'FireworkExplosion',
    'ExplodeDoomShroom': 'DoomShroom',
    'FireMode': 'FireModeBGM',
}


def main():
    reg = json.load(open(REG, encoding='utf-8'))
    sfx = {os.path.splitext(f)[0] for f in os.listdir(os.path.join(SRC, 'raw/sfx'))}
    bgm = {os.path.splitext(f)[0] for f in os.listdir(os.path.join(SRC, 'raw/bgm'))}
    have = sfx | bgm

    table, unresolved = {}, []
    for name in sorted(reg):
        if name in have:
            files = [name]
        else:
            files = sorted(x for x in have if x.startswith(name) and x[len(name):].isdigit())
            if not files:
                alt = ALIAS.get(name)
                files = [alt] if alt in have else []
        if not files:
            unresolved.append(name)
            continue
        table[name] = {
            'files': files,
            'mode': 'single' if len(files) == 1 else 'random',
            'kind': 'bgm' if files[0] in bgm else 'sfx',
        }

    json.dump(table, open(OUT, 'w', encoding='utf-8'), ensure_ascii=False, indent=1, sort_keys=True)
    direct = sum(1 for n, v in table.items() if v['files'] == [n])
    variant = sum(1 for n, v in table.items() if v['mode'] == 'random')
    alias = len(table) - direct - variant
    print('逻辑名 %d 条：同名 %d / 编号变体 %d / 别名 %d / 未解析 %d'
          % (len(table), direct, variant, alias, len(unresolved)))
    print('随机多选 %d 条（原作 AudioStreamRandomizer），单一 %d 条' % (variant, len(table) - variant))
    print('->', os.path.relpath(OUT, ROOT))
    if unresolved:
        print('未解析:', unresolved)


if __name__ == '__main__':
    main()
