#!/usr/bin/env python3
"""从 pck 完整抽取全部音频资源，产出可直接转码的素材目录 + 清单。

pck 内音频有三种容器，处理方式各不相同：

  .oggvorbisstr   Godot RSRC(Resource) 包着 OggPacketSequence，
                  页/包/granule 都在资源里，必须按 Ogg 页格式重新封装成 .ogg
  .mp3str         Godot RSRC 包着 AudioStreamMP3，data 即为原始 MP3 字节流
  .sample         Godot RSRC 包着 AudioStreamWAV，data 是裸 PCM，
                  format=1(16bit)/0(8bit)，需要自己补 RIFF 头才成 WAV

输出：
  work/audio_extract/bgm/<name>.<ext>   BGM 配置引用的曲目（entry/flag1/drums/win）
  work/audio_extract/sfx/<name>.<ext>   其余音效
  work/audio_extract/audio_manifest.json

分类依据是 pck 内 Asset/Config/BGM/Config/*.tres（TowerDefenseBackgroundMusicConfig）
的 entry/flag1/drums/win 四个字段，而不是猜文件名。

幂等：目标文件已存在且大小与清单一致时跳过，--force 强制重抽。
"""
from __future__ import annotations

import argparse
import json
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))

import godot_res4
from pvztool.formats.pck_tool import Pck

DEFAULT_PCK = ROOT / 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
BGM_CFG_DIR = ROOT / 'work/pck_extract/Asset/Config/BGM/Config'
OUT_DIR = ROOT / 'assets-src/audio/raw'
MANIFEST_PATH = ROOT / 'assets-src/audio/audio_manifest.json'

# BGM 配置目录缺失时的兜底（2026-11-05 从 12 个 .tres 读出的全集）
FALLBACK_BGM = {
    'ChooseYourSeeds', 'Grasswalk', 'GrasswalkDrums', 'Moongrains',
    'WateryGraves', 'RigorMormist', 'GrazeTheRoof', 'Zombotany',
    'UltimateBattle', 'Loonboon', 'BrainiacManiac', 'Cerebraw',
    'FireModeBGM', 'FirstIngame', 'MainMenu', 'ZenGarden', 'Win',
}

# BGM 配置里的逻辑键与 pck 内实际资源名不一致时的映射
BGM_ALIAS = {'FireMode': 'FireModeBGM'}


class RawParser(godot_res4.Parser):
    """保留 PACKED_BYTE_ARRAY 的原始字节（原解析器只返回长度）。"""

    def variant(self, depth=0):
        if struct.unpack_from('<I', self.d, self.p)[0] == 31:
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


def ogg_crc(data: bytes) -> int:
    tab = _crc_table()
    crc = 0
    for b in data:
        crc = ((crc << 8) & 0xFFFFFFFF) ^ tab[((crc >> 24) & 0xFF) ^ b]
    return crc


def _lacing(packets):
    out = []
    for p in packets:
        n = len(p)
        while n >= 255:
            out.append(255)
            n -= 255
        out.append(n)
    return out


def build_ogg(pages, granules, serial=0x50495A48) -> bytes:
    """pages: 每页一组 packet；granules: 每页 granule position。"""
    out = bytearray()
    for i, packets in enumerate(pages):
        lace = _lacing(packets)
        flags = 0
        if i == 0:
            flags |= 0x02  # BOS
        if i == len(pages) - 1:
            flags |= 0x04  # EOS
        body = b''.join(packets)
        head = bytearray(b'OggS' + bytes([0, flags]))
        head += struct.pack('<q', int(granules[i]))
        head += struct.pack('<I', serial)
        head += struct.pack('<I', i)
        head += struct.pack('<I', 0)
        head += bytes([len(lace)])
        head += bytes(lace)
        struct.pack_into('<I', head, 22, ogg_crc(bytes(head) + body))
        out += head + body
    return bytes(out)


def rsrc_props(raw: bytes) -> dict:
    pr = RawParser(raw)
    pr.open()
    for _path, _rtype, props in pr.read_all():
        if props is not None:
            return props
    raise RuntimeError('empty RSRC')


def wav_from_pcm(data: bytes, mix_rate: int, fmt: int, stereo: bool) -> bytes:
    """把 AudioStreamWAV 的裸 PCM 包成标准 RIFF/WAVE。"""
    bits = 8 if fmt == 0 else 16
    channels = 2 if stereo else 1
    block = max(1, channels * bits // 8)
    byte_rate = mix_rate * block
    head = b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVEfmt '
    head += struct.pack('<IHHIIHH', 16, 1, channels, mix_rate, byte_rate, block, bits)
    head += b'data' + struct.pack('<I', len(data))
    return head + data


def load_bgm_names() -> set[str]:
    names = set()
    if BGM_CFG_DIR.is_dir():
        for f in sorted(BGM_CFG_DIR.glob('*.tres')):
            text = f.read_text(encoding='utf-8', errors='replace')
            for key in ('entry', 'flag1', 'drums', 'win'):
                m = re.search(r'^%s\s*=\s*"([^"]+)"' % key, text, re.M)
                if m and m.group(1):
                    key = m.group(1)
                    names.add(BGM_ALIAS.get(key, key))
    if not names:
        print('  [warn] 未找到 BGM 配置目录，使用内置兜底集合', file=sys.stderr)
        return set(FALLBACK_BGM)
    # 这几首虽未被 BGM 配置直接引用，但明确是音乐而非音效
    names |= {'MainMenu', 'ZenGarden'}
    return names


def probe(path: Path):
    r = subprocess.run(
        ['ffprobe', '-v', 'error', '-show_entries',
         'format=duration:stream=codec_name,sample_rate,channels',
         '-of', 'json', str(path)],
        capture_output=True, text=True)
    if r.returncode != 0:
        return None
    try:
        d = json.loads(r.stdout or '{}')
    except json.JSONDecodeError:
        return None
    st = (d.get('streams') or [{}])[0]
    fmt = d.get('format') or {}
    return {
        'duration': round(float(fmt.get('duration') or 0), 3),
        'sample_rate': int(st.get('sample_rate') or 0),
        'channels': int(st.get('channels') or 0),
        'codec': st.get('codec_name') or '',
    }


def decode_duration(path: Path):
    """granule 缺失的资源，容器时长是码率估算值，必须解码一遍取真实时长。

    早期实现解析 ffmpeg -f null 的 time= 日志，但该值在尾部会提前停（Mower
    实测 2.650s，真实 2.821s），改为解码成 wav 后按 RIFF 头算，误差为零。
    """
    tmp = path.parent / (path.name + '.duration.wav')
    try:
        subprocess.run(['ffmpeg', '-y', '-v', 'error', '-i', str(path), '-f', 'wav', str(tmp)],
                       check=True, capture_output=True)
        meta = probe(tmp)
        return meta['duration'] if meta else None
    except subprocess.CalledProcessError:
        return None
    finally:
        if tmp.exists():
            tmp.unlink()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pck', type=Path, default=DEFAULT_PCK)
    ap.add_argument('--out', type=Path, default=OUT_DIR)
    ap.add_argument('--force', action='store_true', help='忽略已有文件，全部重抽')
    ap.add_argument('--no-probe', action='store_true', help='跳过 ffprobe 校验')
    args = ap.parse_args()

    bgm_names = load_bgm_names()
    print('BGM 曲目集合 %d 首' % len(bgm_names))

    p = Pck(str(args.pck))
    (args.out / 'bgm').mkdir(parents=True, exist_ok=True)
    (args.out / 'sfx').mkdir(parents=True, exist_ok=True)

    manifest = {}
    stats = {'ogg': 0, 'mp3': 0, 'wav': 0}
    errors = []
    seen = set()

    for e in p.entries:
        path = e['path']
        ext = path.rsplit('.', 1)[-1]
        if ext not in ('oggvorbisstr', 'mp3str', 'sample'):
            continue
        base = path.split('/')[-1]
        name = re.split(r'\.(?:ogg|mp3|wav)-', base)[0]
        if name in seen:
            errors.append('%s: 重名条目 %s' % (path, name))
            continue
        seen.add(name)

        try:
            raw = p.read(e)
            props = rsrc_props(raw)
        except Exception as exc:  # noqa: BLE001
            errors.append('%s: 解析失败 %s' % (path, exc))
            continue

        if ext == 'oggvorbisstr':
            pages = props['packet_data']
            gran = props['granule_positions']
            if len(pages) != len(gran):
                errors.append('%s: 页数/granule 数不一致' % path)
                continue
            blob, kind, out_ext = build_ogg(pages, gran), 'ogg', '.ogg'
        elif ext == 'mp3str':
            blob, kind, out_ext = props['data'], 'mp3', '.mp3'
        else:
            blob = wav_from_pcm(props['data'], int(props.get('mix_rate') or 44100),
                                int(props.get('format') or 1), bool(props.get('stereo')))
            kind, out_ext = 'wav', '.wav'

        category = 'bgm' if name in bgm_names else 'sfx'
        dest = args.out / category / (name + out_ext)
        if args.force or not dest.exists() or dest.stat().st_size != len(blob):
            dest.write_bytes(blob)
        stats[kind] += 1

        info = {'kind': category, 'container': kind, 'file': str(dest.relative_to(args.out)),
                'bytes': len(blob), 'source': path}
        if not args.no_probe:
            meta = probe(dest)
            if meta is None:
                errors.append('%s: ffprobe 无法解码 %s' % (path, dest))
                continue
            info.update(meta)
            if ext == 'oggvorbisstr' and gran[-1] == 0:
                # 源资源没写 granule（4 个音效），ffprobe 的时长是估算，改用解码时长
                real = decode_duration(dest)
                if real is not None:
                    info['duration'] = real
                    info['duration_source'] = 'decode'
            # 兜底：长且立体声的条目一定是曲子，即使名字没出现在 BGM 配置里
            if category == 'sfx' and meta['duration'] >= 30 and meta['channels'] == 2:
                moved = args.out / 'bgm' / dest.name
                if dest.exists():
                    dest.replace(moved)
                dest = moved
                category = 'bgm'
                info['kind'] = 'bgm'
                info['file'] = str(moved.relative_to(args.out))
        manifest[name] = info

    # 归一化：分类规则变过（如 FireMode->FireModeBGM），早期落在错目录的文件在这里自愈
    for _name, info in manifest.items():
        want = args.out / info['kind']
        cur = args.out / info['file']
        if cur.parent != want:
            want.mkdir(parents=True, exist_ok=True)
            target = want / cur.name
            if cur.exists():
                cur.replace(target)
            info['file'] = str(target.relative_to(args.out))

    # 清掉错目录里的同名残留（分类改判后旧副本）
    for _name, info in manifest.items():
        other = args.out / ('sfx' if info['kind'] == 'bgm' else 'bgm')
        stale = other / info['file'].split('/')[-1]
        if stale.exists():
            stale.unlink()

    MANIFEST_PATH.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST_PATH.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=1, sort_keys=True), encoding='utf-8')

    total = sum(v['bytes'] for v in manifest.values())
    bgm = [v for v in manifest.values() if v['kind'] == 'bgm']
    sfx = [v for v in manifest.values() if v['kind'] == 'sfx']
    print('抽取完成：%d 个（ogg %d / mp3 %d / wav %d），%.1f MB'
          % (len(manifest), stats['ogg'], stats['mp3'], stats['wav'], total / 1048576))
    print('  BGM %d 首 %.1f MB，总时长 %.1f 分钟'
          % (len(bgm), sum(v['bytes'] for v in bgm) / 1048576,
             sum(v.get('duration', 0) for v in bgm) / 60))
    print('  SFX %d 个 %.1f MB，总时长 %.1f 分钟'
          % (len(sfx), sum(v['bytes'] for v in sfx) / 1048576,
             sum(v.get('duration', 0) for v in sfx) / 60))
    if errors:
        print('\n问题 %d 条：' % len(errors))
        for msg in errors:
            print('  -', msg)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
