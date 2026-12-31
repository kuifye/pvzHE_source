#!/usr/bin/env python3
"""VPK 体检：zip 结构 + param.sfo 全字段 + eboot SELF 头 + PNG 合规 + 资源条目。

用法: python verify_vpk.py <a.vpk> [期望TITLE_ID] [--ref <参照.vpk>]
"""
import sys, zipfile, struct


def sfo_fields(raw):
    magic, ver, keyofs, valofs, count = struct.unpack_from('<IIIII', raw, 0)
    out = {}
    order = []
    for i in range(count):
        no, al, ty, vs, ts, do = struct.unpack_from('<HBBIII', raw, 20 + i * 16)
        name = raw[keyofs + no:].split(b'\x00', 1)[0].decode('utf-8', 'replace')
        v = raw[valofs + do:valofs + do + vs]
        if ty in (2, 0x204):
            val = v.split(b'\x00', 1)[0].decode('utf-8', 'replace')
        else:
            val = int.from_bytes(v[:4], 'little')
        out[name] = (ty, val)
        order.append(name)
    return out, order, len(raw), (magic, keyofs, valofs, count)


def png_ihdr(d):
    if d[:8] != b'\x89PNG\r\n\x1a\n':
        return None
    w, h, bd, ct = struct.unpack('>IIBB', d[16:26])
    return w, h, bd, ct


def main():
    path = sys.argv[1]
    expect = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith('--') else None
    ok = True
    z = zipfile.ZipFile(path)
    print('=== %s (%d B) ===' % (path, __import__('os').path.getsize(path)))
    bad = z.testzip()
    print('zip.testzip():', bad if bad else 'OK')
    if bad:
        ok = False
    names = z.namelist()
    for n in names:
        i = z.getinfo(n)
        print('  %-44s %9d  ct=%d' % (n, i.file_size, i.compress_type))
    for must in ('sce_sys/param.sfo', 'eboot.bin'):
        if must not in names:
            print('[FAIL] missing', must)
            ok = False

    raw = z.read('sce_sys/param.sfo')
    f, order, ln, hdr = sfo_fields(raw)
    print('--- param.sfo: %d B, %d fields ---' % (ln, len(order)))
    for k in order:
        print('   %-22s = %r' % (k, f[k][1]))
    tid = f.get('TITLE_ID', (0, ''))[1]
    if expect:
        print('TITLE_ID expect %s -> %s' % (expect, 'PASS' if tid == expect else 'FAIL'))
        ok &= (tid == expect)
    elif len(tid) != 9:
        print('[FAIL] TITLE_ID not 9 chars:', repr(tid))
        ok = False

    eb = z.read('eboot.bin')
    magic, ver, sdk, htype, meta = struct.unpack_from('<IIHHI', eb, 0)
    hlen, elfsz, selfsz = struct.unpack_from('<QQQ', eb, 0x10)
    print('--- eboot: %d B, SELF magic=%#x self_size=%d match=%s' % (len(eb), magic, selfsz, selfsz == len(eb)))
    if magic != 0x454353 or selfsz != len(eb):
        ok = False

    print('--- PNG 检查 ---')
    for n in names:
        if n.lower().endswith('.png'):
            d = z.read(n)
            h = png_ihdr(d)
            print('   %-44s %s' % (n, h))
            if h is None:
                ok = False
            elif n.startswith('sce_sys/') and h[3] != 3:
                print('     [warn] sce_sys PNG colortype=%d (参照包是 3=调色板)' % h[3])

    print('RESULT:', 'PASS' if ok else 'FAIL')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
