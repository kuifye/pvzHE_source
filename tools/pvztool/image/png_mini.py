#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""纯标准库 PNG 后端，给没有 Pillow 的机器提供 PIL 风格的最小接口。

工程里大部分资源脚本用 Pillow，编译机上是有的；但开发机/审计环境常常
没有，导致「改了生成脚本却没法本地重跑验证」。这里提供 `Image` 兼容层，
只实现卡面合成本身用到的那几个方法：

    Image.open(path) -> .convert('RGBA')
    Image.new('RGBA', (w, h), color)
    im.width / im.height / im.size
    im.crop((l, t, r, b)) / im.resize((w, h), resample)
    im.alpha_composite(src[, dest=(x, y)]) / im.paste(src, (x, y))
    im.getbbox() / im.save(path)

只支持 8bit RGB / RGBA、非隔行 PNG；这正是本工程烘焙出来的格式。
"""
import binascii
import struct
import zlib

__all__ = ['Image', 'LANCZOS', 'read_png', 'write_png']

LANCZOS = 1  # 占位：面积平均缩放不区分重采样算法


def read_png(path):
    """返回 (w, h, RGBA bytearray)。"""
    with open(path, 'rb') as f:
        data = f.read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('not a PNG: %s' % path)
    pos, idat = 8, bytearray()
    w = h = bd = ct = inter = None
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos + 4])[0]
        typ = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, bd, ct, _comp, _filt, inter = struct.unpack('>IIBBBBB', chunk)
        elif typ == b'IDAT':
            idat += chunk
        elif typ == b'IEND':
            break
    if bd != 8 or inter != 0 or ct not in (2, 6):
        raise ValueError('unsupported PNG: depth=%s color=%s interlace=%s' % (bd, ct, inter))
    bpp = 4 if ct == 6 else 3
    raw = zlib.decompress(bytes(idat))
    stride = w * bpp
    out = bytearray(h * stride)
    prev = bytearray(stride)
    p = 0
    for y in range(h):
        f = raw[p]
        p += 1
        line = bytearray(raw[p:p + stride])
        p += stride
        if f == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 255
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 255
        elif f == 3:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 255
        elif f == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        elif f != 0:
            raise ValueError('bad PNG filter %d' % f)
        out[y * stride:(y + 1) * stride] = line
        prev = line
    if ct == 2:
        rgba = bytearray(w * h * 4)
        for i in range(w * h):
            rgba[i * 4:i * 4 + 3] = out[i * 3:i * 3 + 3]
            rgba[i * 4 + 3] = 255
        out = rgba
    return w, h, out


def write_png(path, w, h, rgba):
    stride = w * 4
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        raw += rgba[y * stride:(y + 1) * stride]

    def ck(t, d):
        return (struct.pack('>I', len(d)) + t + d
                + struct.pack('>I', binascii.crc32(t + d) & 0xffffffff))

    with open(path, 'wb') as f:
        f.write(
            b'\x89PNG\r\n\x1a\n'
            + ck(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
            + ck(b'IDAT', zlib.compress(bytes(raw), 6))
            + ck(b'IEND', b''))


class MiniImage(object):
    """PIL.Image 的最小替身，内部统一 RGBA8。"""

    def __init__(self, w, h, data=None, color=(0, 0, 0, 0)):
        self.width, self.height = w, h
        self.size = (w, h)
        if data is None:
            data = bytearray(bytes(color) * (w * h))
        self.data = bytearray(data)

    @classmethod
    def open(cls, path):
        w, h, d = read_png(path)
        return cls(w, h, d)

    def convert(self, mode):
        if mode not in ('RGBA', 'RGB'):
            raise ValueError('unsupported mode %s' % mode)
        return self

    def save(self, path):
        write_png(path, self.width, self.height, self.data)

    def crop(self, box):
        l, t, r, b = [int(round(v)) for v in box]
        l, t = max(0, l), max(0, t)
        r, b = min(self.width, r), min(self.height, b)
        if r <= l or b <= t:
            return MiniImage(1, 1)
        out = bytearray((r - l) * (b - t) * 4)
        for y in range(t, b):
            s = (y * self.width + l) * 4
            o = (y - t) * (r - l) * 4
            out[o:o + (r - l) * 4] = self.data[s:s + (r - l) * 4]
        return MiniImage(r - l, b - t, out)

    def resize(self, size, resample=None):
        """面积平均 + 预乘 alpha，缩小时不会出黑边。"""
        dw, dh = int(size[0]), int(size[1])
        if dw <= 0 or dh <= 0:
            raise ValueError('bad size')
        out = bytearray(dw * dh * 4)
        for dy in range(dh):
            y0 = dy * self.height // dh
            y1 = max(y0 + 1, (dy + 1) * self.height // dh)
            for dx in range(dw):
                x0 = dx * self.width // dw
                x1 = max(x0 + 1, (dx + 1) * self.width // dw)
                r = g = b = a = n = 0
                for yy in range(y0, y1):
                    for xx in range(x0, x1):
                        s = (yy * self.width + xx) * 4
                        al = self.data[s + 3]
                        r += self.data[s] * al
                        g += self.data[s + 1] * al
                        b += self.data[s + 2] * al
                        a += al
                        n += 1
                if a:
                    o = (dy * dw + dx) * 4
                    out[o] = r // a
                    out[o + 1] = g // a
                    out[o + 2] = b // a
                    out[o + 3] = a // n
        return MiniImage(dw, dh, out)

    def getbbox(self, thresh=0):
        l, t, r, b = self.width, self.height, -1, -1
        for y in range(self.height):
            for x in range(self.width):
                if self.data[(y * self.width + x) * 4 + 3] > thresh:
                    l, r = min(l, x), max(r, x)
                    t, b = min(t, y), max(b, y)
        return (l, t, r + 1, b + 1) if r >= 0 else None

    def alpha_composite(self, src, dest=(0, 0)):
        dx, dy = int(dest[0]), int(dest[1])
        for y in range(src.height):
            ty = dy + y
            if not (0 <= ty < self.height):
                continue
            for x in range(src.width):
                tx = dx + x
                if not (0 <= tx < self.width):
                    continue
                s = (y * src.width + x) * 4
                a = src.data[s + 3]
                if not a:
                    continue
                d = (ty * self.width + tx) * 4
                if a == 255:
                    self.data[d:d + 4] = src.data[s:s + 4]
                else:
                    ia = 255 - a
                    for k in range(3):
                        self.data[d + k] = (src.data[s + k] * a + self.data[d + k] * ia) // 255
                    self.data[d + 3] = max(self.data[d + 3], a)
        return self

    def paste(self, src, dest=(0, 0)):
        """直接覆盖（用于先清空图集里的一格）。"""
        dx, dy = int(dest[0]), int(dest[1])
        for y in range(src.height):
            ty = dy + y
            if not (0 <= ty < self.height):
                continue
            for x in range(src.width):
                tx = dx + x
                if not (0 <= tx < self.width):
                    continue
                s = (y * src.width + x) * 4
                d = (ty * self.width + tx) * 4
                self.data[d:d + 4] = src.data[s:s + 4]
        return self


class _ImageModule(object):
    @staticmethod
    def open(path):
        return MiniImage.open(path)

    @staticmethod
    def new(mode, size, color=(0, 0, 0, 0)):
        if isinstance(color, (tuple, list)) and len(color) == 3:
            color = tuple(color) + (255,)
        return MiniImage(int(size[0]), int(size[1]), color=tuple(color))


Image = _ImageModule()
