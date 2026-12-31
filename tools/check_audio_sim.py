#!/usr/bin/env python3
"""音频管线验收：用 host 仿真器跑 BGM 状态机，核对容器解析与切歌行为。

背景：BGM 在实机上出问题只表现为「静音 / 爆音 / 循环点断 / 变速」，
没有单步调试手段，所以在 PC 上把 audio_bgm.c 的状态机跑一遍再上机。

断言分四类：
  1. 帧解析字节账要平：解码消耗的字节 + ID3 + Xing 帧 == 文件大小
     （漏帧或多算帧会直接体现为循环点错位、时长漂移）
  2. 时长要等于清单里的实测时长（±0.15s），能抓出采样率不一致导致的变速
  3. 循环要真的回跳（seeks > 0），且回跳后还在播
  4. 切歌要淡出→淡入：中途出现接近静音的低谷，之后回到满增益

用法：
    python3 tools/check_audio_sim.py            # 默认抽查曲目
    python3 tools/check_audio_sim.py --all      # 全部 18 首
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIM = ROOT / 'tools/host_probe/build/audio_sim'
ASSETS = ROOT / 'native'
MANIFEST = ROOT / 'assets-src/audio/mp3_manifest.json'

RATE = 48000
SAMPLES_PER_FRAME = 1152
FULL_PEAK = 1000 * 52428 // 65536     # 桩 PCM 幅度 1000 × 满增益 0.8

SPOT = ['ChooseYourSeeds', 'Win', 'Grasswalk', 'Moongrains', 'PvzheMain']


def id3_len(path: Path) -> int:
    """ID3v2 头长度（含 10 字节头，v2.4 有 footer 再 +10）。"""
    with path.open('rb') as fp:
        head = fp.read(10)
    if len(head) < 10 or head[:3] != b'ID3':
        return 0
    size = ((head[6] & 0x7F) << 21) | ((head[7] & 0x7F) << 14) | \
           ((head[8] & 0x7F) << 7) | (head[9] & 0x7F)
    return 10 + size + (10 if head[5] & 0x10 else 0)


def first_frame_len(path: Path) -> int:
    """读 ID3 之后第一帧的帧长（CBR 128k@48k = 384）。"""
    off = id3_len(path)
    with path.open('rb') as fp:
        fp.seek(off)
        hdr = fp.read(4)
    br = {1: 32, 2: 40, 3: 48, 4: 56, 5: 64, 6: 80, 7: 96, 8: 112, 9: 128,
          10: 160, 11: 192, 12: 224, 13: 256, 14: 320}[hdr[2] >> 4]
    rate = {0: 44100, 1: 48000, 2: 32000}[hdr[2] >> 2 & 3]
    pad = (hdr[2] >> 1) & 1
    return 144 * br * 1000 // rate + pad


def run(*args) -> dict:
    out = subprocess.run([str(SIM), str(ASSETS)] + list(args),
                         capture_output=True, text=True)
    if out.returncode != 0:
        raise SystemExit('audio_sim 运行失败：%s\n%s' % (args, out.stderr[-800:]))
    facts = {}
    for line in out.stdout.splitlines():
        if '=' in line:
            k, v = line.split('=', 1)
            facts[k] = v
    return facts


def check_frames(name: str, manifest: dict, errs: list):
    path = ASSETS / 'assets/game/audio/bgm' / (name + '.mp3')
    if not path.exists():
        errs.append('%s: 文件缺失' % name)
        return
    f = run('frames', name)
    frames = int(f['es_frames'])
    got = frames * SAMPLES_PER_FRAME / RATE
    want = manifest[name]['duration']
    if abs(got - want) > 0.15:
        errs.append('%s: 时长不符 解析 %.2fs / 清单 %.2fs（采样率或帧长错了？）'
                    % (name, got, want))
    consumed = int(f['es_bytes'])
    leftover = path.stat().st_size - consumed
    expect = id3_len(path) + first_frame_len(path)
    if leftover != expect:
        errs.append('%s: 字节账不平 剩余 %d / 应为 %d（ID3+Xing）' % (name, leftover, expect))
    if int(f['dec_errors']) != 0:
        errs.append('%s: 解码错误 %s 次' % (name, f['dec_errors']))
    if int(f['first_audible_grain']) < 0:
        errs.append('%s: 全程静音（增益或解码没起来）' % name)
    return frames / SAMPLES_PER_FRAME * RATE


def check_loop(manifest: dict, errs: list):
    name = 'ChooseYourSeeds'
    dur = manifest[name]['duration']
    grains = int(dur * RATE / 512) * 2      # 播两倍时长，必然绕回
    f = run('loop', name, str(grains))
    if int(f['seeks']) < 1:
        errs.append('循环: 播了 %.1fs 仍未回跳' % (grains * 512 / RATE))
    if f['still_playing'] != '1':
        errs.append('循环: 回跳后音乐停了')


def check_switch(manifest: dict, errs: list):
    a, b = 'Grasswalk', 'Moongrains'
    f = run('switch', a, b)
    if f['a_current'] != a:
        errs.append('切歌: 首曲没播起来（%s）' % f['a_current'])
    if f['b_current'] != b:
        errs.append('切歌: 目标曲没生效（%s）' % f['b_current'])
    dip = int(f['dip_grain'])
    # 淡出 360ms ≈ 34 块
    if not 15 <= dip <= 60:
        errs.append('切歌: 静音谷出现在第 %d 块，与 360ms 淡出不符' % dip)
    if int(f['min_peak']) > 40:
        errs.append('切歌: 淡出没降到静音（min_peak=%s）' % f['min_peak'])
    peak = int(f['max_peak'])
    if abs(peak - FULL_PEAK) > 30:
        errs.append('切歌: 满增益峰值 %d 与期望 %d 不符' % (peak, FULL_PEAK))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--all', action='store_true', help='校验全部 18 首 BGM')
    args = ap.parse_args()

    if not SIM.exists():
        raise SystemExit('先运行 tools/host_probe/audio_sim.sh 编译仿真器')

    manifest = json.loads(MANIFEST.read_text(encoding='utf-8'))
    tracks = sorted(k for k, v in manifest.items() if v['kind'] == 'bgm')
    if not args.all:
        tracks = SPOT

    errs = []
    for name in tracks:
        before = len(errs)
        check_frames(name, manifest, errs)
        print('  %-20s %s' % (name, 'ok' if len(errs) == before else '有问题'))
    check_loop(manifest, errs)
    check_switch(manifest, errs)

    if errs:
        print('\n问题 %d 条：' % len(errs))
        for e in errs:
            print('  -', e)
        return 1
    print('\n音频管线验收通过：%d 首曲目帧账平衡、循环可回跳、切歌淡入淡出正常' % len(tracks))
    return 0


if __name__ == '__main__':
    sys.exit(main())
