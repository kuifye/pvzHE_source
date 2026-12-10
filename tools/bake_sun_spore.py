# -*- coding: utf-8 -*-
"""v296：把「阳光孢子.png」烘进 proj_atlas.png，供阳光魅惑菇的孢子弹使用。

用法（在工程根目录）：
    python tools/bake_sun_spore.py

产出的独立素材 native/assets/game/ProjectileSunSpore.png 是 45x43 的
透明底 RGBA（源图 337x176、四周全透明、只有中间一团金色光晕），
烘焙时按 alpha 包围盒 (147,67)-(191,109) 裁切，再原样贴进图集
(208,576) 的空白区。只写入空白像素，已有弹种图元一律不动。

TD_PROJECTILES 表尾对应追加：
    { "SunSpore", 208, 576, 45, 43, 45, 43 },
"""
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ATLAS = os.path.join(ROOT, 'native', 'assets', 'game', 'proj_atlas.png')
SPORE = os.path.join(ROOT, 'native', 'assets', 'game', 'ProjectileSunSpore.png')
# 首次运行用它裁出独立素材；之后素材入库，脚本只依赖 SPORE。
BLOB = r'C:\Users\58330\.workbuddy\blobs\74\74f395ffbccaf8e72db7775839f7ee2927563357059a4266be91300fa37b9900.png'

ATLAS_X, ATLAS_Y = 208, 576
SPORE_W, SPORE_H = 45, 43
CROP_X, CROP_Y = 147, 67


# ---------- 极简 PNG 读写（RGBA8，无第三方依赖） ----------
def load_png(path):
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n', 'not png: ' + path
    pos, idat = 8, b''
    w = h = bd = ct = None
    while pos < len(d):
        ln = struct.unpack('>I', d[pos:pos + 4])[0]
        typ = d[pos + 4:pos + 8]
        data = d[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, bd, ct, _, _, _ = struct.unpack('>IIBBBBB', data)
        elif typ == b'IDAT':
            idat += data
        elif typ == b'IEND':
            break
    assert bd == 8, 'need 8-bit png'
    bpp = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ct]
    stride = w * bpp
    raw = zlib.decompress(idat)
    out = bytearray(w * h * 4)
    prev = bytearray(stride)
    p = 0
    for y in range(h):
        f = raw[p]
        p += 1
        line = bytearray(raw[p:p + stride])
        p += stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1:
                line[x] = (line[x] + a) & 255
            elif f == 2:
                line[x] = (line[x] + b) & 255
            elif f == 3:
                line[x] = (line[x] + ((a + b) >> 1)) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[x] = (line[x] + pr) & 255
        for x in range(w):
            i, o = x * bpp, (y * w + x) * 4
            if ct == 6:
                out[o:o + 4] = line[i:i + 4]
            elif ct == 2:
                out[o:o + 3] = line[i:i + 3]
                out[o + 3] = 255
            elif ct == 0:
                v = line[i]
                out[o] = out[o + 1] = out[o + 2] = v
                out[o + 3] = 255
            elif ct == 4:
                v = line[i]
                out[o] = out[o + 1] = out[o + 2] = v
                out[o + 3] = line[i + 1]
            else:
                raise SystemExit('palette png unsupported')
        prev = line
    return w, h, out


def save_png(path, w, h, rgba):
    raw = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))

    def chunk(t, data):
        return (struct.pack('>I', len(data)) + t + data
                + struct.pack('>I', zlib.crc32(t + data) & 0xffffffff))

    png = (b'\x89PNG\r\n\x1a\n'
           + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
           + chunk(b'IDAT', zlib.compress(raw, 6))
           + chunk(b'IEND', b''))
    open(path, 'wb').write(png)


def make_spore():
    if os.path.exists(SPORE):
        w, h, d = load_png(SPORE)
        print('reuse', SPORE, w, h)
    else:
        w, h, d = load_png(BLOB)
        print('source', BLOB, w, h)
        out = bytearray(SPORE_W * SPORE_H * 4)
        for y in range(SPORE_H):
            for x in range(SPORE_W):
                s = ((CROP_Y + y) * w + (CROP_X + x)) * 4
                o = (y * SPORE_W + x) * 4
                out[o:o + 4] = d[s:s + 4]
        save_png(SPORE, SPORE_W, SPORE_H, out)
        print('wrote', SPORE)
        d = out
    return d


def main():
    spore = make_spore()
    aw, ah, atlas = load_png(ATLAS)
    print('atlas', aw, ah)
    if ATLAS_X + SPORE_W > aw or ATLAS_Y + SPORE_H > ah:
        raise SystemExit('atlas too small')

    # 只写空白区：目标矩形内若已有不透明像素，直接拒绝，避免盖掉别的弹种。
    for y in range(ATLAS_Y, ATLAS_Y + SPORE_H):
        for x in range(ATLAS_X, ATLAS_X + SPORE_W):
            if atlas[(y * aw + x) * 4 + 3] > 4:
                raise SystemExit('target rect not empty at (%d,%d)' % (x, y))

    for y in range(SPORE_H):
        for x in range(SPORE_W):
            s = (y * SPORE_W + x) * 4
            o = ((ATLAS_Y + y) * aw + (ATLAS_X + x)) * 4
            atlas[o:o + 4] = spore[s:s + 4]

    save_png(ATLAS, aw, ah, atlas)
    print('baked SunSpore -> (%d,%d,%d,%d) in %s' %
          (ATLAS_X, ATLAS_Y, SPORE_W, SPORE_H, ATLAS))
    print('TD_PROJECTILES row: { "SunSpore", %d, %d, %d, %d, %d, %d },' %
          (ATLAS_X, ATLAS_Y, SPORE_W, SPORE_H, SPORE_W, SPORE_H))


if __name__ == '__main__':
    main()
