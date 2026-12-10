#!/usr/bin/env python3
"""从原作 pck 还原游戏 BGM，并生成 C 侧查表头文件。

链路（全部来自原作数据，无自绘/自编素材）：
  Asset/Config/BGM/BGMResource.json          关卡 bgm 名 -> 配置 UID
  Asset/Config/BGM/Config/TowerDefense*.tres UID -> flag1 主战斗曲目名
  .godot/imported/<Track>.ogg-*.oggvorbisstr Godot RSRC 容器（Vorbis 包序列）

Godot 4 的 AudioStreamOggVorbis 并不保存完整 Ogg 文件，而是把每个 Ogg 页
里的 Vorbis 包拆开存进 OggPacketSequence.packet_data / granule_positions。
本脚本按原页边界重新封装 OggS 页头（含 Ogg CRC），还原成标准 .ogg 文件，
再由 PSV 上的 stb_vorbis 直接解码，无需重编码、无音质损失。

用法： cd <repo> && PYTHONPATH=tools python3 tools/extract_bgm.py
产物： assets-src/bgm/*.ogg
       native/src/audio/bgm_data.h
"""
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

import godot_res4
from pvztool.formats.pck_tool import Pck

PCK = os.path.join(ROOT, 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
OUT_OGG = os.path.join(ROOT, 'assets-src/bgm')
OUT_HEADER = os.path.join(ROOT, 'native/src/audio/bgm_data.h')

# 原作里不在 TowerDefense*.tres 中的两条：主菜单 / 入场选卡（所有配置的 entry）。
EXTRA_KEYS = {
    'Menu': 'MainMenu',
    'Pick': 'ChooseYourSeeds',
}


class RawParser(godot_res4.Parser):
    """保留 PACKED_BYTE_ARRAY 的原始字节（现役解析器只返回长度）。"""

    def variant(self, depth=0):
        t = struct.unpack_from('<I', self.d, self.p)[0]
        if t == 31:  # VARIANT_PACKED_BYTE_ARRAY
            self.p += 4
            n = self.u32()
            raw = self.d[self.p:self.p + n]
            self.p += n
            self.advance_padding(n)
            return raw
        return super().variant(depth)


_CRC_TABLE = None


def _crc_table():
    global _CRC_TABLE
    if _CRC_TABLE is None:
        tab = []
        for i in range(256):
            r = i << 24
            for _ in range(8):
                r = ((r << 1) ^ 0x04C11DB7) & 0xFFFFFFFF if r & 0x80000000 else (r << 1) & 0xFFFFFFFF
            tab.append(r)
        _CRC_TABLE = tab
    return _CRC_TABLE


def ogg_crc(data):
    tab = _crc_table()
    crc = 0
    for b in data:
        crc = ((crc << 8) & 0xFFFFFFFF) ^ tab[((crc >> 24) & 0xFF) ^ b]
    return crc


def lacing(packets):
    out = []
    for p in packets:
        n = len(p)
        while n >= 255:
            out.append(255)
            n -= 255
        out.append(n)
    return out


def build_ogg(pages, granules, serial=0x50495A48):
    """pages: 每页一组 Vorbis 包；granules: 每页 granule position。"""
    out = bytearray()
    for i, packets in enumerate(pages):
        lace = lacing(packets)
        flags = (0x02 if i == 0 else 0) | (0x04 if i == len(pages) - 1 else 0)
        body = b''.join(packets)
        head = bytearray(b'OggS' + bytes([0, flags]))
        head += struct.pack('<q', int(granules[i]))
        head += struct.pack('<I', serial)
        head += struct.pack('<I', i)
        head += struct.pack('<I', 0)  # CRC 占位
        head += bytes([len(lace)])
        head += bytes(lace)
        struct.pack_into('<I', head, 22, ogg_crc(head + body))
        out += head + body
    return bytes(out)


def restore_ogg(raw):
    pr = RawParser(raw)
    pr.open()
    for _path, rtype, props in pr.read_all():
        if rtype == 'OggPacketSequence':
            pages = props['packet_data']
            gran = props['granule_positions']
            if len(pages) != len(gran):
                raise ValueError('packet_data / granule_positions 数量不符')
            if not all(isinstance(pk, bytes) for pg in pages for pk in pg):
                raise ValueError('packet_data 不是原始字节数组')
            return build_ogg(pages, gran), int(props['sampling_rate'])
    raise ValueError('未找到 OggPacketSequence')


def main():
    p = Pck(PCK)

    # ---- 1. 名字 -> 配置 UID ----
    res_json = None
    for e in p.entries:
        if e['path'].endswith('Asset/Config/BGM/BGMResource.json'):
            res_json = json.loads(p.read(e).decode('utf-8'))
            break
    assert res_json, '缺少 BGMResource.json'
    uid_to_name = {uid: name for name, uid in res_json.items()}

    # ---- 2. 配置 UID -> 主战斗曲目 ----
    mapping = {}
    for e in p.entries:
        if not e['path'].startswith('Asset/Config/BGM/Config/') or not e['path'].endswith('.tres'):
            continue
        text = p.read(e).decode('utf-8', 'replace')
        m_uid = re.search(r'\[gd_resource[^\]]*uid="(uid://[^"]+)"', text)
        m_flag = re.search(r'^flag1\s*=\s*"([^"]+)"', text, re.M)
        if not (m_uid and m_flag):
            continue
        name = uid_to_name.get(m_uid.group(1))
        if name:
            mapping[name] = m_flag.group(1)
    mapping.update(EXTRA_KEYS)

    # ---- 3. 曲目名 -> RSRC entry ----
    by_track = {}
    for e in p.entries:
        if e['path'].endswith('.oggvorbisstr'):
            track = e['path'].split('/')[-1].split('.ogg-')[0]
            by_track.setdefault(track, e)

    os.makedirs(OUT_OGG, exist_ok=True)
    os.makedirs(os.path.dirname(OUT_HEADER), exist_ok=True)

    rows = []
    rates = {}
    total = 0
    for key in sorted(mapping):
        track = mapping[key]
        e = by_track.get(track)
        if not e:
            print('[skip] %-18s -> %-18s (无 oggvorbisstr，可能是 mp3)' % (key, track))
            continue
        data, rate = restore_ogg(p.read(e))
        fn = track + '.ogg'
        with open(os.path.join(OUT_OGG, fn), 'wb') as f:
            f.write(data)
        rates[track] = rate
        total += len(data)
        rows.append((key, fn, rate))
        print('[ok]   %-18s -> %-18s %8d B  %d Hz' % (key, track, len(data), rate))

    # ---- 4. 生成 C 查表 ----
    with open(OUT_HEADER, 'w', encoding='utf-8') as f:
        f.write('/* 自动生成，勿手改 —— 由 tools/extract_bgm.py 从原作 pck 还原\n'
                ' * key  ：关卡 TowerDefenseLevelConfig.bgm，或 Menu / Pick\n'
                ' * file ：VPK 内 assets/game/bgm/ 下的原作 Ogg Vorbis 文件\n'
                ' * rate ：原作采样率（MainMenu 为 48000，其余 44100）\n'
                ' */\n'
                '#ifndef BGM_DATA_H\n#define BGM_DATA_H\n\n'
                'typedef struct {\n'
                '\tconst char *key;\n'
                '\tconst char *file;\n'
                '\tint rate;\n'
                '} BgmTrack;\n\n'
                'static const BgmTrack BGM_TRACKS[] = {\n')
        for key, fn, rate in rows:
            f.write('\t{ "%s", "%s", %d },\n' % (key, fn, rate))
        f.write('};\n\n'
                '#define BGM_TRACK_COUNT ((int)(sizeof(BGM_TRACKS) / sizeof(BGM_TRACKS[0])))\n\n'
                '#endif /* BGM_DATA_H */\n')

    print('\n%d 首 / %d 个 key / 合计 %.2f MB -> %s' %
          (len(rates), len(rows), total / 1048576.0, OUT_OGG))
    print('头文件 -> %s' % OUT_HEADER)
    # 关卡表里的 9 个 bgm 值必须全部覆盖，否则进关卡会静音。
    level_bgm = {'Frontlawn', 'FrontlawnNight', 'Backyard', 'BackyardNight', 'Roof',
                 'RoofNight', 'UltimateBattle', 'Loonboon', 'BrainiacManiac'}
    missing = level_bgm - {r[0] for r in rows}
    if missing:
        raise SystemExit('ERROR: 关卡 BGM 未覆盖: %s' % ', '.join(sorted(missing)))


if __name__ == '__main__':
    main()
