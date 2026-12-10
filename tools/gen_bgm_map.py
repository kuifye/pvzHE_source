#!/usr/bin/env python3
"""从 pck 解包出的 BGM 配置生成「逻辑键 -> 曲目」映射表。

TowerDefenseBackgroundMusicConfig 的四个 AudioStream 字段：
  entry  开局/选卡
  flag1  战斗主曲
  drums  分层鼓（僵尸越多越响，原版白天前院专用）
  win    胜利乐
关卡表 TD_LEVEL_TABLE.bgm 用的就是这里的文件名（去掉 TowerDefense 前缀）。
"""
import glob
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CFG = os.path.join(ROOT, 'work/pck_extract/Asset/Config/BGM/Config')
OUT = os.path.join(ROOT, 'work/audio_extract/bgm_map.json')

# 配置里的键与 pck 内实际资源名不一致的情况
ALIAS = {'FireMode': 'FireModeBGM'}


def main():
    out = {}
    for f in sorted(glob.glob(os.path.join(CFG, '*.tres'))):
        text = open(f, encoding='utf-8', errors='replace').read()
        entry = {'file': os.path.basename(f)}
        for key in ('translate', 'entry', 'flag1', 'drums', 'win'):
            m = re.search(r'^%s\s*=\s*"([^"]*)"' % key, text, re.M)
            if m and m.group(1):
                val = m.group(1)
                entry[key] = val
                if key in ('entry', 'flag1', 'drums', 'win'):
                    entry.setdefault('resources', {})[key] = ALIAS.get(val, val)
        name = os.path.basename(f)[len('TowerDefense'):-len('.tres')]
        out[name] = entry
    json.dump(out, open(OUT, 'w', encoding='utf-8'), ensure_ascii=False, indent=1, sort_keys=True)
    for k, v in sorted(out.items()):
        r = v.get('resources', {})
        print('%-16s flag1=%-14s drums=%-16s win=%s'
              % (k, r.get('flag1', '-'), r.get('drums', '-'), r.get('win', '-')))
    print('共 %d 条 -> %s' % (len(out), os.path.relpath(OUT, ROOT)))


if __name__ == '__main__':
    main()
