#!/usr/bin/env python3
"""Godot 4.x .ctex (GST2) 解码器 —— 杂交版美术导出工具。

格式依据 godot 4.7-stable 源码:
  scene/resources/compressed_texture.cpp: CompressedTexture2D::_load_data / load_image_from_file

  header (36 B):
    0  "GST2"
    4  u32 version
    8  u32 width
    12 u32 height
    16 u32 df       (FormatBits: 1<<22 STREAM, 1<<23 HAS_MIPMAPS, 1<<24 DETECT_3D,
                     1<<26 DETECT_NORMAL, 1<<27 DETECT_ROUGNESS) —— 只是标志位，不含图像格式
    20 u32 mipmap_limit
    24..36 3×u32 reserved
  image stream:
    36 u32 data_format (0=IMAGE 原始压缩/未压缩, 1=PNG, 2=WEBP, 3=BASIS_UNIVERSAL)
    40 u16 w
    42 u16 h
    44 u32 mipmaps
    48 u32 Image::Format
  之后:
    - PNG/WEBP: 每个 mip 前有 u32 size，再跟数据块
    - IMAGE   : 原始像素/块压缩数据，大小 = get_image_data_size(w,h,format,mipmaps)

用法:
  python ctex_dump.py <file.ctex|pck:pck路径:内部路径> <out.png> [--mip N]
  或批量: python ctex_dump.py --pck <game.pck> --outdir <dir> --filter <substr> [--limit 50]
"""
import struct, sys, os, io

try:
    from PIL import Image
except ImportError:
    Image = None

# ---- Godot Image::Format (4.7) ----
F_L8, F_LA8, F_R8, F_RG8, F_RGB8, F_RGBA8, F_RGBA4444, F_RGB565 = range(8)
F_RF, F_RGF, F_RGBF, F_RGBAF, F_RH, F_RGH, F_RGBH, F_RGBAH, F_RGBE9995 = range(8, 17)
F_DXT1, F_DXT3, F_DXT5, F_RGTC_R, F_RGTC_RG = 17, 18, 19, 20, 21
F_BPTC_RGBA, F_BPTC_RGBF, F_BPTC_RGBFU = 22, 23, 24
F_ETC, F_ETC2_R11, F_ETC2_R11S, F_ETC2_RG11, F_ETC2_RG11S, F_ETC2_RGB8, F_ETC2_RGBA8 = 25, 26, 27, 28, 29, 30, 31
F_ETC2_RGB8A1, F_ETC2_RA_AS_RG, F_DXT5_RA_AS_RG = 32, 33, 34

RAW_MODES = {
    F_L8: ('L', 1), F_LA8: ('LA', 2), F_R8: ('L', 1), F_RG8: ('LA', 2),
    F_RGB8: ('RGB', 3), F_RGBA8: ('RGBA', 4), F_RGBA4444: ('RGBA4444', 2),
    F_RGB565: ('RGB565', 2),
}


def _c565(c):
    r = (c >> 11) & 0x1F
    g = (c >> 5) & 0x3F
    b = c & 0x1F
    return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))


def _bc1_block(blk, out, x0, y0, w, h, dxt1_alpha):
    c0, c1 = struct.unpack_from('<HH', blk, 0)
    idx = struct.unpack_from('<I', blk, 4)[0]
    p0, p1 = _c565(c0), _c565(c1)
    if c0 > c1 or not dxt1_alpha:
        pal = [p0, p1,
               tuple((2 * a + b) // 3 for a, b in zip(p0, p1)),
               tuple((a + 2 * b) // 3 for a, b in zip(p0, p1))]
        alphas = [255] * 4
    else:
        pal = [p0, p1,
               tuple((a + b) // 2 for a, b in zip(p0, p1)),
               (0, 0, 0)]
        alphas = [255, 255, 255, 0]
    for i in range(16):
        px, py = x0 + (i & 3), y0 + (i >> 2)
        if px >= w or py >= h:
            continue
        k = (idx >> (2 * i)) & 3
        r, g, b = pal[k]
        out[py * w + px] = (r, g, b, alphas[k])


def _bc3_block(blk, out, x0, y0, w, h):
    a0, a1 = blk[0], blk[1]
    abits = int.from_bytes(blk[2:8], 'little')
    if a0 > a1:
        apal = [a0, a1] + [((7 - i) * a0 + i * a1) // 7 for i in range(1, 7)]
    else:
        apal = [a0, a1] + [((5 - i) * a0 + i * a1) // 5 for i in range(1, 5)] + [0, 255]
    b = blk[8:]
    c0, c1 = struct.unpack_from('<HH', b, 0)
    idx = struct.unpack_from('<I', b, 4)[0]
    p0, p1 = _c565(c0), _c565(c1)
    pal = [p0, p1,
           tuple((2 * x + y) // 3 for x, y in zip(p0, p1)),
           tuple((x + 2 * y) // 3 for x, y in zip(p0, p1))]
    for i in range(16):
        px, py = x0 + (i & 3), y0 + (i >> 2)
        if px >= w or py >= h:
            continue
        r, g, bb = pal[(idx >> (2 * i)) & 3]
        a = apal[(abits >> (3 * i)) & 7]
        out[py * w + px] = (r, g, bb, a)


def _bc2_block(blk, out, x0, y0, w, h):
    abits = int.from_bytes(blk[0:8], 'little')
    b = blk[8:]
    c0, c1 = struct.unpack_from('<HH', b, 0)
    idx = struct.unpack_from('<I', b, 4)[0]
    p0, p1 = _c565(c0), _c565(c1)
    pal = [p0, p1,
           tuple((2 * x + y) // 3 for x, y in zip(p0, p1)),
           tuple((x + 2 * y) // 3 for x, y in zip(p0, p1))]
    for i in range(16):
        px, py = x0 + (i & 3), y0 + (i >> 2)
        if px >= w or py >= h:
            continue
        r, g, bb = pal[(idx >> (2 * i)) & 3]
        a = ((abits >> (4 * i)) & 0xF) * 17
        out[py * w + px] = (r, g, bb, a)


def decode_blocks(data, w, h, fmt):
    out = [(0, 0, 0, 0)] * (w * h)
    bw, bh = (w + 3) // 4, (h + 3) // 4
    bsz = 8 if fmt == F_DXT1 else 16
    need = bw * bh * bsz
    if len(data) < need:
        raise ValueError('data too short for %dx%d fmt=%d: %d < %d' % (w, h, fmt, len(data), need))
    for by in range(bh):
        for bx in range(bw):
            off = (by * bw + bx) * bsz
            blk = data[off:off + bsz]
            if fmt == F_DXT1:
                _bc1_block(blk, out, bx * 4, by * 4, w, h, True)
            elif fmt == F_DXT3:
                _bc2_block(blk, out, bx * 4, by * 4, w, h)
            elif fmt in (F_DXT5, F_DXT5_RA_AS_RG):
                _bc3_block(blk, out, bx * 4, by * 4, w, h)
            else:
                raise NotImplementedError('block fmt %d' % fmt)
    img = Image.new('RGBA', (w, h))
    img.putdata(out)
    return img


def decode_ctex(raw):
    if raw[:4] != b'GST2':
        raise ValueError('not GST2')
    ver, w, h, df, mipmap_limit = struct.unpack_from('<IIIII', raw, 4)
    dd, iw, ih, nmip, ifmt = struct.unpack_from('<IHHII', raw, 36)
    off = 52
    if dd in (1, 2):  # PNG / WEBP
        mips = []
        for _ in range(nmip + 1):
            (sz,) = struct.unpack_from('<I', raw, off)
            off += 4
            blob = raw[off:off + sz]
            off += sz
            mips.append(Image.open(io.BytesIO(blob)))
        img = mips[0]
        return img.convert('RGBA'), dict(w=iw, h=ih, fmt='png/webp', data_format=dd, mips=nmip)
    if dd == 0:
        if ifmt in (F_DXT1, F_DXT3, F_DXT5, F_DXT5_RA_AS_RG):
            img = decode_blocks(raw[off:], iw, ih, ifmt)
            return img, dict(w=iw, h=ih, fmt='bc', data_format=0, mips=nmip)
        if ifmt in RAW_MODES:
            mode, bpp = RAW_MODES[ifmt]
            img = Image.frombytes('RGBA' if mode in ('RGBA', 'RGBA4444') else ('RGB' if mode == 'RGB' else 'L'),
                                  (iw, ih), raw[off: off + iw * ih * bpp],
                                  'raw', mode) if mode in ('L', 'RGB', 'RGBA') else None
            if img is None:
                raise NotImplementedError('raw mode %s' % mode)
            return img.convert('RGBA'), dict(w=iw, h=ih, fmt='raw', data_format=0, mips=nmip)
        raise NotImplementedError('Image::Format %d' % ifmt)
    raise NotImplementedError('data_format %d' % dd)


def decode_array(raw, layer=0):
    """GSTL 纹理数组（CompressedTextureLayered::_load_data）。
    头 36B: 'GSTL',ver,layer_count,type,df,mipmap_limit,3×reserved
    之后每个 layer 复用 load_image_from_file（同 ctex 的 image stream）。"""
    if raw[:4] != b'GSTL':
        raise ValueError('not GSTL')
    ver, layers, typ, df, ml = struct.unpack_from('<IIIII', raw, 4)
    off = 36
    info = []
    cur = None
    for i in range(layers):
        dd, iw, ih, nmip, ifmt = struct.unpack_from('<IHHII', raw, off)
        off += 16
        if dd in (1, 2):
            for _ in range(nmip + 1):
                (sz,) = struct.unpack_from('<I', raw, off)
                off += 4
                blob = raw[off:off + sz]
                off += sz
                if i == layer:
                    cur = Image.open(io.BytesIO(blob)).convert('RGBA')
        else:
            bw, bh = (iw + 3) // 4, (ih + 3) // 4
            bsz = 8 if ifmt == F_DXT1 else 16
            need = bw * bh * bsz * (1 if nmip == 0 else 2)
            if i == layer:
                cur = decode_blocks(raw[off:off + bw * bh * bsz], iw, ih, ifmt)
                info = [dict(layer=i, w=iw, h=ih, fmt=ifmt)]
            off += need
    if cur is None:
        raise ValueError('layer %d not found / unsupported' % layer)
    return cur, info[0] if info else dict(layer=layer)


def main():
    args = sys.argv[1:]
    if not args:
        print(__doc__)
        return 1
    if args[0] == '--pck':

        from pvztool.formats.pck_tool import Pck
        pck, outdir = args[1], args[args.index('--outdir') + 1]
        flt = args[args.index('--filter') + 1] if '--filter' in args else ''
        limit = int(args[args.index('--limit') + 1]) if '--limit' in args else 10**9
        p = Pck(pck)
        os.makedirs(outdir, exist_ok=True)
        n = 0
        for e in p.entries:
            if not e['path'].endswith('.ctex') or flt not in e['path']:
                continue
            if n >= limit:
                break
            try:
                img, meta = decode_ctex(p.read(e))
            except Exception as ex:
                print('[skip] %s : %s' % (e['path'], ex))
                continue
            dst = os.path.join(outdir, os.path.basename(e['path']).split('.png-')[0] + '.png')
            img.save(dst)
            print('[ok] %-60s %dx%d %s -> %s' % (os.path.basename(e['path'])[:60], meta['w'], meta['h'], meta['fmt'], os.path.basename(dst)))
            n += 1
        print('# done', n)
        return 0
    src, dst = args[0], args[1]
    if src.startswith('pck:'):
        _, pck, inner = src.split(':', 2)

        from pvztool.formats.pck_tool import Pck
        p = Pck(pck)
        e = p.find(inner)
        raw = p.read(e)
    else:
        raw = open(src, 'rb').read()
    img, meta = decode_ctex(raw)
    img.save(dst)
    print('# %dx%d %s -> %s' % (meta['w'], meta['h'], meta['fmt'], dst))
    return 0


if __name__ == '__main__':
    sys.exit(main())
