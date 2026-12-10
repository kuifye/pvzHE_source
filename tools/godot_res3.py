#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Godot 4 二进制资源 (.res) 读取器 —— 适配杂交版 0.30（Godot 4.7.x 导出）。

头布局与 core/io/resource_format_binary.cpp 一致：
  "RSRC", big_endian(u32), use_real64(u32), ver_major, ver_minor, ver_format,
  ustring type, u64 importmd_ofs, u32 flags, u64 uid,
  [flags & HAS_SCRIPT_CLASS] ustring script_class,
  RESERVED_FIELDS × u32, u32 string_table_size, strings…,
  u32 ext_count, ext × [type, path, uid(u64)],
  u32 int_count, int × [path, u64 offset]
每个 internal resource 在 offset 处：ustring type, u32 pc, pc × [属性名, Variant]

因为 reserved 字段个数在版本间会变，这里**不硬编码**，而是用首个基础属性名
`resource_local_to_scene` 反查字符串表起点，稳。
"""
import struct, sys

V_NIL, V_BOOL, V_INT, V_FLOAT, V_STRING = 0, 1, 2, 3, 4
V_RECT2, V_VEC2, V_VEC3, V_COLOR = 8, 9, 10, 20
V_STRINGNAME, V_NODEPATH, V_RID, V_OBJECT = 21, 22, 23, 24
V_DICT, V_ARRAY = 26, 27
V_PBYTE, V_PINT32, V_PINT64, V_PFLOAT32, V_PFLOAT64, V_PSTRING = 28, 29, 30, 31, 32, 33
V_PVEC2, V_PVEC3, V_PCOLOR = 34, 35, 36
OBJ_EMPTY, OBJ_INTERNAL, OBJ_EXTERNAL_IDX, OBJ_EXTERNAL = 0, 1, 2, 3

ANCHOR = b'resource_local_to_scene'


class Res:
    def __init__(self, d):
        self.d = d
        self.p = 0
        self.strings = []
        self.ext = []
        self.internal = []
        self.use_double = False
        self._header()

    def _header(self):
        d = self.d
        assert d[:4] == b'RSRC', 'not RSRC'
        self.use_double = bool(struct.unpack_from('<I', d, 8)[0])
        base = d[12:24]                       # ver_major/minor/format
        self.ver = struct.unpack('<III', base)
        # 属性名表定位
        idx = d.find(ANCHOR)
        if idx < 0:
            raise ValueError('anchor not found')
        start = idx - 4                       # 第一项的 len 前缀
        cnt = struct.unpack_from('<I', d, start - 4)[0]
        pos = start
        for _ in range(cnt):
            n = struct.unpack_from('<I', d, pos)[0]
            self.strings.append(d[pos + 4:pos + 4 + n].split(b'\x00', 1)[0].decode('utf-8', 'replace'))
            pos += 4 + n
        # ext
        n_ext = struct.unpack_from('<I', d, pos)[0]
        pos += 4
        for _ in range(n_ext):
            t_len = struct.unpack_from('<I', d, pos)[0]
            t = d[pos + 4:pos + 4 + t_len].split(b'\x00', 1)[0].decode('utf-8', 'replace')
            pos += 4 + t_len
            p_len = struct.unpack_from('<I', d, pos)[0]
            p = d[pos + 4:pos + 4 + p_len].split(b'\x00', 1)[0].decode('utf-8', 'replace')
            pos += 4 + p_len
            uid = struct.unpack_from('<Q', d, pos)[0]
            pos += 8
            self.ext.append((t, p, uid))
        # int
        n_int = struct.unpack_from('<I', d, pos)[0]
        pos += 4
        for _ in range(n_int):
            p_len = struct.unpack_from('<I', d, pos)[0]
            p = d[pos + 4:pos + 4 + p_len].split(b'\x00', 1)[0].decode('utf-8', 'replace')
            pos += 4 + p_len
            off = struct.unpack_from('<Q', d, pos)[0]
            pos += 8
            self.internal.append((p, off))

    # ---- 基础 ----
    def u32(self):
        v = struct.unpack_from('<I', self.d, self.p)[0]
        self.p += 4
        return v

    def i32(self):
        v = struct.unpack_from('<i', self.d, self.p)[0]
        self.p += 4
        return v

    def u64(self):
        v = struct.unpack_from('<Q', self.d, self.p)[0]
        self.p += 8
        return v

    def real(self):
        if self.use_double:
            v = struct.unpack_from('<d', self.d, self.p)[0]
            self.p += 8
        else:
            v = struct.unpack_from('<f', self.d, self.p)[0]
            self.p += 4
        return v

    def ustring(self):
        n = self.u32()
        if n == 0:
            return ''
        s = self.d[self.p:self.p + n]
        self.p += n
        return s.split(b'\x00', 1)[0].decode('utf-8', 'replace')

    def gs(self):
        """_get_string(): u32 索引，高位 0x80000000 表示内联"""
        idx = self.u32()
        if idx & 0x80000000:
            n = idx & 0x7FFFFFFF
            s = self.d[self.p:self.p + n]
            self.p += n
            return s.split(b'\x00', 1)[0].decode('utf-8', 'replace')
        return self.strings[idx] if idx < len(self.strings) else '<%d>' % idx

    def variant(self, depth=0):
        if depth > 10:
            raise ValueError('deep')
        t = self.u32()
        if t == V_NIL:
            return None
        if t == V_BOOL:
            return bool(self.u32())
        if t == V_INT:
            return self.i32()
        if t == V_FLOAT:
            return self.real()
        if t == V_STRING:
            return self.ustring()
        if t == 5:  # StringName in vector<Name>? falls through to gs
            return self.gs()
        if t == V_STRINGNAME:
            return self.gs()
        if t == V_VEC2:
            return (self.real(), self.real())
        if t == V_RECT2:
            return tuple(self.real() for _ in range(4))
        if t == V_VEC3:
            return tuple(self.real() for _ in range(3))
        if t == V_COLOR:
            return tuple(self.real() for _ in range(4))
        if t == V_NODEPATH:
            names = [self.gs() for _ in range(self.u32())]
            subs = [self.gs() for _ in range(self.u32())]
            ab = self.u32()
            return (names, subs, ab)
        if t == V_OBJECT:
            ot = self.u32()
            if ot == OBJ_EMPTY:
                return None
            if ot == OBJ_INTERNAL:
                return {'int': self.u32()}
            if ot == OBJ_EXTERNAL_IDX:
                i = self.u32()
                return {'ext': i, 'path': self.ext[i][1] if i < len(self.ext) else '?'}
            if ot == OBJ_EXTERNAL:
                et = self.ustring()
                p = self.ustring()
                return {'path': p, 'type': et}
            raise ValueError('objtype %d' % ot)
        if t == V_DICT:
            n = self.u32()
            out = {}
            for _ in range(n):
                k = self.variant(depth + 1)
                v = self.variant(depth + 1)
                out[str(k)] = v
            return out
        if t == V_ARRAY:
            n = self.u32()
            return [self.variant(depth + 1) for _ in range(n)]
        if t == V_PBYTE:
            n = self.u32()
            b = self.d[self.p:self.p + n]
            self.p += n
            return b
        if t in (V_PINT32, V_PFLOAT32):
            n = self.u32()
            fmt = '<%d%s' % (n, 'i' if t == V_PINT32 else 'f')
            v = list(struct.unpack_from(fmt, self.d, self.p))
            self.p += 4 * n
            return v
        if t in (V_PINT64, V_PFLOAT64):
            n = self.u32()
            fmt = '<%d%s' % (n, 'q' if t == V_PINT64 else 'd')
            v = list(struct.unpack_from(fmt, self.d, self.p))
            self.p += 8 * n
            return v
        if t == V_PSTRING:
            return [self.ustring() for _ in range(self.u32())]
        if t == V_PVEC2:
            return [(self.real(), self.real()) for _ in range(self.u32())]
        if t == V_PVEC3:
            n = self.u32()
            self.p += 12 * n
            return '<pvec3 %d>' % n
        if t == V_PCOLOR:
            n = self.u32()
            self.p += 16 * n
            return '<pcolor %d>' % n
        if t == V_RID:
            return '<rid>'
        raise ValueError('variant %d @%#x' % (t, self.p - 4))

    def props(self, index=None):
        if index is None:
            index = len(self.internal) - 1
        self.p = self.internal[index][1]
        rtype = self.ustring()
        pc = self.u32()
        out = {}
        for _ in range(pc):
            name = self.gs()
            out[name] = self.variant()
        return rtype, out


def load(path):
    return Res(open(path, 'rb').read())


if __name__ == '__main__':
    r = load(sys.argv[1])
    print('ver=%s use_double=%d strings=%d ext=%d int=%d' % (r.ver, r.use_double, len(r.strings), len(r.ext), len(r.internal)))
    for i, (p, o) in enumerate(r.internal):
        print(' internal[%d] %s @%#x' % (i, p, o))
    rtype, props = r.props()
    print('type=%s props=%d' % (rtype, len(props)))
    for k, v in props.items():
        s = repr(v)
        print('  %-28s = %s%s' % (k, s[:100], ' …' if len(s) > 100 else ''))
