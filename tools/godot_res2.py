#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Godot 4 二进制资源 (.res) 读取器 —— 严格照 core/io/resource_format_binary.cpp 实现。

实测确认的格式（杂交版 0.30，Godot 4.7.x 导出）：
  header:
    "RSRC", big_endian(u32), use_real64(u32), ver_major, ver_minor, ver_patch
    ustring type
    ustring script_class          （空串表示没有）
  string table:  u32 count, count × ustring      （属性名池）
  external resources: u32 count, count × [ ustring type, ustring path, u64 uid ]
  internal resources: u32 count, count × [ ustring path, u64 offset ]
  每个 internal resource 在 offset 处: ustring type, u32 pc, pc × [ 属性名, Variant ]
  _get_string(): u32 id；id & 0x80000000 → 内联字符串(长度 = id & 0x7FFFFFFF)；否则 string_table[id]
  ustring: u32 len(含结尾 \\0) + len 字节，无对齐填充
"""
import struct, sys


class R:
    def __init__(self, d):
        self.d = d
        self.p = 0

    def u32(self):
        v = struct.unpack_from('<I', self.d, self.p)[0]
        self.p += 4
        return v

    def u64(self):
        v = struct.unpack_from('<Q', self.d, self.p)[0]
        self.p += 8
        return v

    def i32(self):
        v = struct.unpack_from('<i', self.d, self.p)[0]
        self.p += 4
        return v

    def real(self, use_double):
        if use_double:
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
        raw = self.d[self.p:self.p + n]
        self.p += n
        return raw.split(b'\x00', 1)[0].decode('utf-8', 'replace')


V_NIL, V_BOOL, V_INT, V_FLOAT, V_STRING, V_VNAME = 0, 1, 2, 3, 4, 5
V_RECT2, V_VEC2, V_VEC3, V_COLOR = 8, 9, 10, 20
V_STRINGNAME, V_NODEPATH, V_RID, V_OBJECT = 21, 22, 23, 24
V_DICT, V_ARRAY = 26, 27
V_PBYTE, V_PINT32, V_PINT64, V_PFLOAT32, V_PFLOAT64, V_PSTRING = 28, 29, 30, 31, 32, 33
V_PVEC2, V_PVEC3, V_PCOLOR = 34, 35, 36
OBJ_EMPTY, OBJ_INTERNAL, OBJ_EXTERNAL_IDX, OBJ_EXTERNAL = 0, 1, 2, 3


class ResFile:
    def __init__(self, data):
        self.d = data
        self.r = R(data)
        self.strings = []
        self.ext = []
        self.internal = []
        self.use_double = False
        self._open()

    def _open(self):
        r = self.r
        assert self.d[:4] == b'RSRC', 'not RSRC'
        r.p = 4
        r.u32()
        self.use_double = bool(r.u32())
        self.ver = (r.u32(), r.u32(), r.u32())
        self.type = r.ustring()
        self.script_class = r.ustring()
        n = r.u32()
        self.strings = [r.ustring() for _ in range(n)]
        n_ext = r.u32()
        for _ in range(n_ext):
            t = r.ustring()
            p = r.ustring()
            u = r.u64()
            self.ext.append((t, p, u))
        n_int = r.u32()
        for _ in range(n_int):
            p = r.ustring()
            off = r.u64()
            self.internal.append((p, off))

    def get_string(self):
        idx = self.r.u32()
        if idx & 0x80000000:
            n = idx & 0x7FFFFFFF
            raw = self.d[self.r.p:self.r.p + n]
            self.r.p += n
            return raw.split(b'\x00', 1)[0].decode('utf-8', 'replace')
        return self.strings[idx] if idx < len(self.strings) else '<bad:%d>' % idx

    def variant(self, depth=0):
        r = self.r
        t = r.u32()
        if depth > 12:
            raise ValueError('too deep')
        if t == V_NIL:
            return None
        if t == V_BOOL:
            return bool(r.u32())
        if t == V_INT:
            return r.i32()
        if t == V_FLOAT:
            return r.real(self.use_double)
        if t == V_STRING:
            return r.ustring()
        if t in (V_STRINGNAME, V_VNAME):
            return self.get_string()
        if t == V_VEC2:
            return (r.real(self.use_double), r.real(self.use_double))
        if t == V_RECT2:
            return tuple(round(r.real(self.use_double), 3) for _ in range(4))
        if t == V_VEC3:
            return tuple(r.real(self.use_double) for _ in range(3))
        if t == V_COLOR:
            return tuple(round(r.real(self.use_double), 3) for _ in range(4))
        if t == V_NODEPATH:
            names = [self.get_string() for _ in range(r.u32())]
            subs = [self.get_string() for _ in range(r.u32())]
            ab = r.u32()
            return {'names': names, 'subnames': subs, 'abs': ab}
        if t == V_OBJECT:
            ot = r.u32()
            if ot == OBJ_EMPTY:
                return None
            if ot == OBJ_INTERNAL:
                i = r.u32()
                return {'internal': i}
            if ot == OBJ_EXTERNAL_IDX:
                i = r.u32()
                return {'ext': i, 'path': self.ext[i][1] if i < len(self.ext) else '?'}
            if ot == OBJ_EXTERNAL:
                et = r.ustring()
                p = r.ustring()
                return {'ext_old': p, 'type': et}
            raise ValueError('objtype %d' % ot)
        if t == V_DICT:
            n = r.u32()
            out = {}
            for _ in range(n):
                k = self.variant(depth + 1)
                v = self.variant(depth + 1)
                out[str(k)] = v
            return out
        if t == V_ARRAY:
            n = r.u32()
            return [self.variant(depth + 1) for _ in range(n)]
        if t == V_PBYTE:
            n = r.u32()
            r.p += n
            return '<bytes:%d>' % n
        if t in (V_PINT32, V_PFLOAT32):
            n = r.u32()
            r.p += 4 * n
            return '<packed32:%d>' % n
        if t in (V_PINT64, V_PFLOAT64):
            n = r.u32()
            r.p += 8 * n
            return '<packed64:%d>' % n
        if t == V_PSTRING:
            n = r.u32()
            return [r.ustring() for _ in range(n)]
        if t == V_PVEC2:
            n = r.u32()
            return [(r.real(self.use_double), r.real(self.use_double)) for _ in range(n)]
        if t == V_PVEC3:
            n = r.u32()
            r.p += 12 * n
            return '<pvec3:%d>' % n
        if t == V_PCOLOR:
            n = r.u32()
            r.p += 16 * n
            return '<pcolor:%d>' % n
        if t == V_RID:
            return '<rid>'
        raise ValueError('unknown variant %d at %#x' % (t, r.p - 4))

    def props(self, index=None):
        if index is None:
            index = len(self.internal) - 1
        path, off = self.internal[index]
        self.r.p = off
        rtype = self.r.ustring()
        pc = self.r.u32()
        out = {}
        for _ in range(pc):
            name = self.get_string()
            out[name] = self.variant()
        return rtype, out


def load_file(path):
    return ResFile(open(path, 'rb').read())


def load_pck(pck_path, inner):
    sys.path.insert(0, __file__.rsplit('/', 1)[0])
    from pck_tool import Pck
    p = Pck(pck_path)
    e = p.find(inner)
    if not e:
        raise SystemExit('not found: ' + inner)
    return ResFile(p.read(e))


if __name__ == '__main__':
    if len(sys.argv) < 2:
        print('usage: godot_res.py <file.res> | <pck> <inner path>')
        sys.exit(1)
    rf = load_file(sys.argv[1]) if len(sys.argv) == 2 else load_pck(sys.argv[1], sys.argv[2])
    print('type=%s script_class=%r strings=%d ext=%d int=%d use_double=%d ver=%s' %
          (rf.type, rf.script_class, len(rf.strings), len(rf.ext), len(rf.internal),
           rf.use_double, rf.ver))
    for i, (path, off) in enumerate(rf.internal):
        print('  internal[%d] %s @%#x' % (i, path, off))
    for idx in range(len(rf.internal)):
        rtype, props = rf.props(idx)
        print('--- internal[%d] type=%s props=%d' % (idx, rtype, len(props)))
        for k, v in props.items():
            print('    %-30s = %s' % (k, str(v)[:150]))
