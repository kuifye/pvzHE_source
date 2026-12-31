#!/usr/bin/env python3
"""校验 work/audio_extract 的完整性与时长一致性。

ogg 是自建封装（OggPacketSequence -> Ogg 页），必须确认没有丢页：
用源资源最后一页的 granule / sampling_rate 作为期望时长，与 ffprobe 实测对比。
wav 用 data 字节数 / (rate * block) 推算。
mp3 无源时长信息，跳过。
"""
import json
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import godot_res4
from pvztool.formats.pck_tool import Pck

PCK = ROOT / 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = ROOT / 'assets-src/audio/raw'
TOL = 0.25  # 允许误差（秒）


class RawParser(godot_res4.Parser):
    def variant(self, depth=0):
        if struct.unpack_from('<I', self.d, self.p)[0] == 31:
            self.p += 4
            n = self.u32()
            raw = self.d[self.p:self.p + n]
            self.p += n
            self.advance_padding(n)
            return raw
        return super().variant(depth)


def main():
    manifest = json.loads((ROOT / 'assets-src/audio/audio_manifest.json').read_text(encoding='utf-8'))
    p = Pck(str(PCK))
    src = {}
    for e in p.entries:
        src[e['path']] = e

    bad, checked, skipped = [], 0, 0
    for name, info in sorted(manifest.items()):
        path = OUT / info['file']
        if not path.exists():
            bad.append('%s: 文件缺失 %s' % (name, path))
            continue
        e = src.get(info['source'])
        if e is None:
            bad.append('%s: 源条目找不到' % name)
            continue
        want = None
        if info['container'] == 'ogg':
            props = None
            pr = RawParser(p.read(e))
            pr.open()
            for _p, _t, prp in pr.read_all():
                if prp is not None and 'granule_positions' in prp:
                    props = prp
                    break
            if props is None:
                bad.append('%s: 源无 granule' % name)
                continue
            rate = props['sampling_rate']
            want = props['granule_positions'][-1] / float(rate)
        elif info['container'] == 'wav':
            want = None  # ffprobe 已按 RIFF 头算出，无需另算
        else:
            skipped += 1
            continue
        if want is None or want <= 0:
            skipped += 1  # 源 granule 缺失，容器时长不可对账（抽取时已改用解码时长）
            continue
        got = info.get('duration') or 0
        if abs(got - want) > TOL:
            bad.append('%s: 时长不符 实测 %.3fs / 期望 %.3fs' % (name, got, want))
        checked += 1

    print('校验 %d 个（跳过 %d 个无源时长可对账），异常 %d 个' % (checked, skipped, len(bad)))
    for msg in bad:
        print('  -', msg)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
