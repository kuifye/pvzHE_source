#!/usr/bin/env python3
"""从 assets-src/audio/bgm_map.json 生成 native/src/audio/bgm_tracks.h。

bgm_map.json 由 tools/gen_bgm_map.py 从 pck 内的 12 个
Asset/Config/BGM/Config/TowerDefense*.tres 解析而来：

    entry   选卡/开局曲
    flag1   战斗主曲        <- 关卡表 TD_LEVEL_TABLE.bgm 指向这一层
    drums   分层鼓（只有白天前院配了，且比主曲短，需要按主曲循环段落对齐）
    win     胜利乐

关卡表里的键与这里的键同名（如 "FrontlawnNight"），所以运行时就靠这张表
把 TD_LEVEL_TABLE[i].bgm 翻成实际曲目名。

用法：
    python3 tools/gen_bgm_tracks.py
"""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'assets-src/audio/bgm_map.json'
OUT = ROOT / 'native/src/audio/bgm_tracks.h'

HEADER = """\
/* bgm_tracks.h —— 关卡 BGM 逻辑键 -> 曲目名映射表
 *
 * 本文件由 tools/gen_bgm_tracks.py 从 assets-src/audio/bgm_map.json 生成，
 * 数据源头是 pck 内的 Asset/Config/BGM/Config/TowerDefense*.tres，请勿手改。
 *
 * entry  选卡/开局    flag1  战斗主曲    drums  分层鼓(可空)    win  胜利乐
 */
#ifndef BGM_TRACKS_H
#define BGM_TRACKS_H

typedef struct {
\tconst char *key;      /* TD_LEVEL_TABLE.bgm 的取值 */
\tconst char *entry;
\tconst char *battle;
\tconst char *win;
\tconst char *drums;
} BgmLevelTrack;

static const BgmLevelTrack BGM_LEVEL_TRACKS[] = {
"""

FOOTER = """\
};
#define BGM_LEVEL_TRACK_COUNT ((int)(sizeof(BGM_LEVEL_TRACKS) / sizeof(BGM_LEVEL_TRACKS[0])))

#endif /* BGM_TRACKS_H */
"""


def cstr(value):
    if not value:
        return 'NULL'
    return '"%s"' % value


def main():
    data = json.loads(SRC.read_text(encoding='utf-8'))
    rows = []
    for key in sorted(data):
        res = data[key].get('resources') or {}
        battle = res.get('flag1')
        if not battle:
            print('  [skip] %s 没有 flag1' % key)
            continue
        rows.append('    { %-16s %-18s %-18s %-8s %s },' % (
            cstr(key) + ',', cstr(res.get('entry')) + ',', cstr(battle) + ',',
            cstr(res.get('win')) + ',', cstr(res.get('drums'))))

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(HEADER + '\n'.join(rows) + '\n' + FOOTER, encoding='utf-8')
    print('写入 %s：%d 条' % (OUT.relative_to(ROOT), len(rows)))
    for row in rows:
        print(row)


if __name__ == '__main__':
    main()
