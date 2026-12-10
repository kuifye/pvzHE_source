#!/usr/bin/env python3
"""把 assets-src/audio/raw 的音频素材离线转成 MP3，输出到 native/assets/game/audio。

为什么全部转 MP3
----------------
PS Vita 的硬件解码器 SceAudiodec 只支持 AT9 / MP3 / AAC，不支持 OGG。
全部统一成 MP3 后可以走 SCE_AUDIODEC_TYPE_MP3 硬解，CPU 占用接近零，
同时把 65.1MB 的 OGG 压到 44MB 左右。

码率策略
--------
  BGM  128kbps CBR / 48000Hz / 立体声
  SFX   64kbps CBR / 48000Hz / 单声道

SFX 统一单声道：原素材里只有 3 个立体声短音效，单声道听感差异可忽略，体积省一半。
采样率统一 48000：Vita 的 MAIN 输出端口在 3.60 上只接受 48000。

已是 MP3 的源（PvzheMain）直接复制，不做二次编码。

幂等：目标比源新则跳过；--force 强制重转。
"""
from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / 'assets-src/audio/raw'
MANIFEST_IN = ROOT / 'assets-src/audio/audio_manifest.json'
OUT = ROOT / 'native/assets/game/audio'
MANIFEST_OUT = ROOT / 'assets-src/audio/mp3_manifest.json'

# MAIN 输出端口在 FW 3.60 只接受 48000，素材统一转到这里，运行时零重采样。
AUDIO_RATE = 48000

PROFILES = {
    'bgm': {'bitrate': '128k', 'channels': 2},
    'sfx': {'bitrate': '64k', 'channels': 1},
}


def probe(path: Path):
    r = subprocess.run(
        ['ffprobe', '-v', 'error', '-show_entries',
         'format=duration,size,bit_rate:stream=codec_name,sample_rate,channels',
         '-of', 'json', str(path)],
        capture_output=True, text=True)
    if r.returncode != 0:
        return None
    d = json.loads(r.stdout or '{}')
    st = (d.get('streams') or [{}])[0]
    fmt = d.get('format') or {}
    return {
        'duration': round(float(fmt.get('duration') or 0), 3),
        'bytes': int(fmt.get('size') or 0),
        'bit_rate': int(fmt.get('bit_rate') or 0),
        'sample_rate': int(st.get('sample_rate') or 0),
        'channels': int(st.get('channels') or 0),
        'codec': st.get('codec_name') or '',
    }


def transcode(src: Path, dst: Path, profile: dict) -> bool:
    dst.parent.mkdir(parents=True, exist_ok=True)
    if src.suffix.lower() == '.mp3':
        # 只有采样率已经是目标值才能直接复制：PvzheMain 是 44100 的原始 mp3，
        # 直接复用会让它在 48000 通道上快放 8.8%（音高上一档），必须重编码。
        meta = probe(src)
        if meta and meta['sample_rate'] == AUDIO_RATE and meta['channels'] == profile['channels']:
            shutil.copyfile(src, dst)
            return True
    cmd = [
        'ffmpeg', '-y', '-v', 'error', '-i', str(src),
        '-map_metadata', '-1', '-vn', '-sn', '-dn',
        '-c:a', 'libmp3lame',
        '-b:a', profile['bitrate'],
        '-ar', str(AUDIO_RATE),
        '-ac', str(profile['channels']),
        '-write_xing', '1',
        str(dst),
    ]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print('  [fail] %s: %s' % (src.name, r.stderr.strip()[:200]), file=sys.stderr)
        return False
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--raw', type=Path, default=RAW)
    ap.add_argument('--out', type=Path, default=OUT)
    ap.add_argument('--force', action='store_true')
    args = ap.parse_args()

    manifest = json.loads(MANIFEST_IN.read_text(encoding='utf-8'))
    out_manifest = {}
    errors = []
    done = skipped = copied = 0
    src_total = dst_total = 0.0
    duration_total = {'bgm': 0.0, 'sfx': 0.0}

    for name, info in sorted(manifest.items()):
        kind = info['kind']
        profile = PROFILES[kind]
        src = args.raw / info['file']
        if not src.exists():
            errors.append('%s: 源缺失 %s' % (name, src))
            continue
        dst = args.out / kind / (name + '.mp3')
        fresh = (dst.exists() and not args.force
                 and dst.stat().st_mtime >= src.stat().st_mtime
                 and dst.stat().st_size > 0)
        if fresh:
            skipped += 1
        else:
            if not transcode(src, dst, profile):
                errors.append('%s: 转码失败' % name)
                continue
            done += 1
            if src.suffix.lower() == '.mp3' and probe(dst) and probe(dst)['sample_rate'] == AUDIO_RATE \
                    and dst.stat().st_size == src.stat().st_size:
                copied += 1

        meta = probe(dst)
        if meta is None:
            errors.append('%s: 产物无法解码' % name)
            continue
        src_dur = info.get('duration') or 0
        if src_dur and abs(meta['duration'] - src_dur) > 0.20:
            errors.append('%s: 时长偏差 源 %.3fs / 产物 %.3fs'
                          % (name, src_dur, meta['duration']))
        out_manifest[name] = {
            'kind': kind,
            'file': str(dst.relative_to(args.out)),
            'bytes': meta['bytes'],
            'duration': meta['duration'],
            'bit_rate': meta['bit_rate'],
            'sample_rate': meta['sample_rate'],
            'channels': meta['channels'],
            'source_bytes': info['bytes'],
            'source_duration': src_dur,
        }
        src_total += info['bytes']
        dst_total += meta['bytes']
        duration_total[kind] += meta['duration']

    args.out.mkdir(parents=True, exist_ok=True)
    MANIFEST_OUT.write_text(
        json.dumps(out_manifest, ensure_ascii=False, indent=1, sort_keys=True), encoding='utf-8')

    for kind in ('bgm', 'sfx'):
        n = sum(1 for v in out_manifest.values() if v['kind'] == kind)
        b = sum(v['bytes'] for v in out_manifest.values() if v['kind'] == kind)
        print('  %-4s %3d 个  %6.1f MB  %5.1f 分钟'
              % (kind, n, b / 1048576, duration_total[kind] / 60))
    print('转码 %d 个（其中直接复制 %d 个），跳过 %d 个' % (done, copied, skipped))
    print('体积 %.1f MB -> %.1f MB（%+.1f%%）'
          % (src_total / 1048576, dst_total / 1048576,
             (dst_total / src_total - 1) * 100 if src_total else 0))
    print('输出：%s' % args.out.relative_to(ROOT))
    if errors:
        print('\n问题 %d 条：' % len(errors))
        for msg in errors:
            print('  -', msg)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
