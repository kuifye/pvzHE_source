#!/usr/bin/env python3
"""按"能装的黄金参照包"的 zip 元数据重建 VPK（不依赖 vita-pack-vpk）。

关键点（都是和参照包二进制比对出来的，不是猜的）：
  - 参照包由 Linux 下的 minizip/vita-pack-vpk 生成：create_system=3(Unix)、
    create_version=0x033F、external_attr=0x81B60000、deflate 条目 flag_bits=0x0002
  - urandom: stored(ct=0)、version_needed=10、flag=0
  - 条目顺序：param.sfo, eboot.bin, icon0, pic0, bg, startup, template.xml, urandom
  - 前 7 个 deflate，路径单斜杠
Python zipfile 默认写 DOS 元数据(create_system=0/ea=0x01800000)，与参照不同；
这里显式对齐，尽量消除"容器层面的差异变量"。

用法:
  python build_vpk.py --ref <参照.vpk> --eboot <eboot.bin> --sfo <param.sfo> --out <out.vpk>
  python build_vpk.py --ref ... --eboot ... --sfo ... --out ... --titleid PVZHYB011
"""
import zipfile, struct, sys, os, argparse, shutil

ORDER = ["sce_sys/param.sfo", "eboot.bin", "sce_sys/icon0.png", "sce_sys/pic0.png",
         "sce_sys/livearea/contents/bg.png", "sce_sys/livearea/contents/startup.png",
         "sce_sys/livearea/contents/template.xml", "urandom"]


def patch_sfo(raw, new_title_id=None, new_title=None):
    """长度守恒地改 SFO 里的字符串字段（TITLE_ID / TITLE / STITLE）。
    长度守恒很关键：改完总字节数必须与参照完全一致（912B），否则可能触发 0x80105A03。"""
    _, ver, keyofs, valofs, count = struct.unpack_from('<IIIII', raw, 0)
    want = {}
    if new_title_id:
        if len(new_title_id) != 9:
            raise ValueError('title id must be 9 chars')
        want['TITLE_ID'] = new_title_id.encode()
    if new_title:
        want['TITLE'] = new_title.encode()
        want['STITLE'] = new_title.encode()
    for i in range(count):
        base = 20 + i * 16
        no, al, ty, vs, ts, do = struct.unpack_from('<HBBIII', raw, base)
        name = raw[keyofs + no:].split(b'\x00', 1)[0].decode()
        if name in want:
            v = want[name]
            if len(v) > vs:
                raise ValueError('%s: %r too long (%d > field size %d)' % (name, v, len(v), vs))
            pos = valofs + do
            raw = raw[:pos] + v + b'\x00' * (vs - len(v)) + raw[pos + vs:]
    return raw


def build(ref, eboot, sfo, out, title_id=None, title=None):
    zr = zipfile.ZipFile(ref)
    assets = {n: zr.read(n) for n in ORDER if n not in ('eboot.bin', 'sce_sys/param.sfo')}
    raw_sfo = open(sfo, 'rb').read() if sfo else zr.read('sce_sys/param.sfo')
    raw_sfo = patch_sfo(raw_sfo, title_id, title)
    eb = open(eboot, 'rb').read()

    # 取参照每条目的元数据做模板
    tmpl = {}
    for i in zr.infolist():
        tmpl[i.filename] = i

    with zipfile.ZipFile(out, 'w') as zo:
        for name in ORDER:
            data = raw_sfo if name == 'sce_sys/param.sfo' else (eb if name == 'eboot.bin' else assets[name])
            src = tmpl[name]
            zi = zipfile.ZipInfo(name, date_time=src.date_time)
            zi.create_system = src.create_system
            zi.external_attr = src.external_attr
            zi.internal_attr = src.internal_attr
            zi.compress_type = src.compress_type
            if src.compress_type == zipfile.ZIP_DEFLATED:
                # 参照用 deflate 最强压缩 → flag bit1 = 0x0002
                zi.flag_bits |= 0x0002
            zo.writestr(zi, data)
    return out


def verify(path, expect_title_id=None):
    d = open(path, 'rb').read()
    i = d.rfind(b'PK\x05\x06')
    _, dn, _, _, cnt, cdsize, cdoff, clen = struct.unpack_from('<IHHHHIIH', d, i)
    print(' EOCD entries=%d cd_off=%d' % (cnt, cdoff))
    z = zipfile.ZipFile(path)
    print(' testzip:', z.testzip())
    for info in z.infolist():
        print('  %-42s ct=%d us=%d cs=%d flags=%#06x sys=%d ea=%#010x' % (
            info.filename, info.compress_type, info.file_size, info.compress_size,
            info.flag_bits, info.create_system, info.external_attr))
    raw = z.read('sce_sys/param.sfo')
    _, _, keyofs, valofs, count = struct.unpack_from('<IIIII', raw, 0)
    vals = {}
    for k in range(count):
        no, al, ty, vs, ts, do = struct.unpack_from('<HBBIII', raw, 20 + k * 16)
        name = raw[keyofs + no:].split(b'\x00', 1)[0].decode()
        v = raw[valofs + do:valofs + do + vs]
        vals[name] = v.split(b'\x00', 1)[0].decode('utf-8', 'replace') if ty in (2, 0x204) else int.from_bytes(v[:4], 'little')
    print('  SFO len=%d TITLE_ID=%r TITLE=%r CATEGORY=%r VERSION=%r' % (
        len(raw), vals.get('TITLE_ID'), vals.get('TITLE'), vals.get('CATEGORY'), vals.get('VERSION')))
    eb = z.read('eboot.bin')
    magic, ver, sdk, htype, meta = struct.unpack_from('<IIHHI', eb, 0)
    hlen, elfsz, selfsz = struct.unpack_from('<QQQ', eb, 0x10)
    print('  eboot=%d SELF magic=%#x self_size=%d match=%s' % (len(eb), magic, selfsz, selfsz == len(eb)))
    if expect_title_id:
        print('  TITLE_ID check:', 'PASS' if vals.get('TITLE_ID') == expect_title_id else 'FAIL')


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--ref', required=True)
    ap.add_argument('--eboot', required=True)
    ap.add_argument('--sfo', default=None)
    ap.add_argument('--out', required=True)
    ap.add_argument('--titleid', default=None)
    ap.add_argument('--title', default=None)
    a = ap.parse_args()
    build(a.ref, a.eboot, a.sfo, a.out, a.titleid, a.title)
    print('=== built', a.out, os.path.getsize(a.out), 'bytes')
    verify(a.out, a.titleid)
