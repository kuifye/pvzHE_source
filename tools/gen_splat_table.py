#!/usr/bin/env python3
"""生成 native/src/audio/sfx_splat_table.h —— 弹丸专属命中音（splatAudio）表。

逆向依据（不是猜的）：
  PVZ_Hybrid/pvz_src_decompiled/pvz_src/BulletField.cs

      private void PlaySplatData(int index) {
          string splatAudio = reference.config.splatAudio;
          if (!string.IsNullOrEmpty(splatAudio) && AudioManager.Instance != null)
              AudioManager.Instance.AudioPlay(splatAudio);
      }

  即命中时直接播**这颗弹丸自己的** splatAudio；只有写了这个字段的弹种才有，
  其余保持引擎默认（本工程 = SplatNormal0..2 随机）。

配置来源：work/pck_extract/Asset/Config/Projectile/<组>/<名字>.tres
  [resource] 段里的 name（= TD_PROJECTILES 用的弹种名）与 splatAudio。

只收 TD_PROJECTILES 里真实存在的弹种：MegaFirePea / IceFirePow / Chest 等
在 native 弹种表里根本没有，生成进来就是死条目。
"""
from __future__ import annotations

import glob
import os
import re
import sys

ROOT = os.environ.get('PVZ_ROOT') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROJ_DIR = os.path.join(ROOT, 'work/pck_extract/Asset/Config/Projectile')
TD_PLANT = os.path.join(ROOT, 'native/src/orig/td_plant.h')
PCM_HDR = os.path.join(ROOT, 'native/src/audio/sfx_pcm_table.h')
OUT = os.path.join(ROOT, 'native/src/audio/sfx_splat_table.h')


def td_projectile_names() -> list[str]:
    src = open(TD_PLANT, encoding='utf-8').read()
    block = src[src.index('TD_PROJECTILES[]'):src.index('#define TD_PROJECTILE_COUNT')]
    return re.findall(r'\{\s*"([A-Za-z0-9]+)"', block)


def resident_names() -> set[str]:
    src = open(PCM_HDR, encoding='utf-8').read()
    return set(re.findall(r'\{\s*"([A-Za-z0-9]+)"', src))


def config_splat() -> dict[str, tuple[str, str]]:
    """弹种名 -> (splatAudio, 来源文件名)。"""
    out: dict[str, tuple[str, str]] = {}
    for path in glob.glob(os.path.join(PROJ_DIR, '**/*.tres'), recursive=True):
        text = open(path, encoding='utf-8', errors='ignore').read()
        if 'splatAudio' not in text:
            continue
        tail = text[text.rfind('[resource]'):]          # 只看真正的资源段
        name = re.search(r'^name\s*=\s*"([^"]*)"', tail, re.M)
        splat = re.search(r'^splatAudio\s*=\s*"([^"]*)"', tail, re.M)
        if not name or not splat:
            continue
        if splat.group(1):
            out.setdefault(name.group(1), (splat.group(1), os.path.basename(path)))
    return out


def main() -> int:
    want = td_projectile_names()
    splat = config_splat()
    resident = resident_names()

    rows = [(n, splat[n][0]) for n in want if n in splat]
    rows.sort()

    missing = sorted({s for _, s in rows if s not in resident})
    if missing:
        print('[fail] 这些命中音不在常驻 PCM 表里，先加进 gen_sfx_pcm.py 的 RESIDENT:')
        for m in missing:
            print('   ', m)
        return 1

    lines = [
        '/* sfx_splat_table.h —— 生成物，勿手改',
        ' * 来源：tools/gen_splat_table.py（读 pck 内 Projectile/*.tres 的 splatAudio）',
        ' *',
        ' * 原作 BulletField.PlaySplatData() 命中时直接播这颗弹丸的 splatAudio。',
        ' * 只有写了该字段的弹种才在表里；查不到 = 走 SplatNormal0..2 随机。',
        ' *',
        ' * 覆盖 %d / %d 个弹种（其余 .tres 没写 splatAudio，或该弹种 native 未接入）。' % (len(rows), len(want)),
        ' */',
        '#ifndef SFX_SPLAT_TABLE_H',
        '#define SFX_SPLAT_TABLE_H',
        '',
        'typedef struct {',
        '\tconst char *ptype;   /* TD_PROJECTILES[].name */',
        '\tconst char *sfx;     /* 逻辑音名（AudioResource.json 口径） */',
        '} SfxSplatEntry;',
        '',
        '#define SFX_SPLAT_COUNT %du' % len(rows),
        '',
        'static const SfxSplatEntry SFX_SPLAT_TABLE[SFX_SPLAT_COUNT] = {',
    ]
    for n, s in rows:
        lines.append('\t{ "%s", "%s" },' % (n, s))
    lines += ['};', '', '#endif /* SFX_SPLAT_TABLE_H */', '']

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
    print('sfx_splat_table.h: %d 条' % len(rows))
    for n, s in rows:
        print('  %-14s -> %s' % (n, s))
    return 0


if __name__ == '__main__':
    sys.exit(main())
