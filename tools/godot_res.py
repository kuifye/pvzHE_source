#!/usr/bin/env python3
"""Godot 4 二进制资源 (.res / RSRC) 属性提取器。

实测格式（杂交版 0.30，Godot 4.7 导出）:
  0x00 "RSRC"
  0x04 big_endian(u32)  0x08 use_real64(u32)
  0x0C ver_major, 0x10 ver_minor, 0x14 ver_patch
  ... type / script_class ...
  字符串表 = 属性名表：u32 count，然后每项 u32 len + bytes（含 \\0，**无对齐填充**）
  之后：ext 资源表、int 资源表，再按 int 资源的 offset 读属性值

用法:
  python godot_res.py <pck> <res 内部路径>            # 打印全部属性
  python godot_res.py <pck> <res 内部路径> cost hitpoints   # 只打印指定字段
"""
import struct, sys


class Rd:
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

    def f64(self):
        v = struct.unpack_from('<d', self.d, self.p)[0]
        self.p += 8
        return v

    def f32(self):
        v = struct.unpack_from('<f', self.d, self.p)[0]
        self.p += 4
        return v

    def s(self):
        n = self.u32()
        raw = self.d[self.p:self.p + n]
        self.p += n
        return raw.split(b'\x00', 1)[0].decode('utf-8', 'replace')


V_NIL, V_BOOL, V_INT, V_FLOAT, V_STRING, V_STRINGNAME = 0, 1, 2, 3, 4, 5
V_VEC2, V_RECT2, V_VEC3, V_TRANS2, V_PLANE, V_QUAT, V_AABB, V_BASIS, V_TRANS3, V_COLOR = range(10, 20)
V_NODEPATH, V_RID = 22, 23
V_OBJECT, V_DICT, V_ARRAY = 24, 26, 27
V_PBYTE, V_PINT32, V_PFLOAT32, V_PSTR, V_PVEC3, V_PCOLOR = 28, 29, 30, 31, 32, 33
V_PINT64, V_PFLOAT64, V_PVEC2 = 40, 41, 42


def read_variant(r, depth=0):
    t = r.u32()
    if depth > 8:
        raise ValueError('variant nesting too deep')
    if t == V_NIL:
        return None
    if t == V_BOOL:
        return bool(r.u32())
    if t == V_INT:
        v = struct.unpack_from('<i', r.d, r.p)[0]
        r.p += 4
        return v
    if t == V_FLOAT:
        return r.f64()
    if t == V_STRING:
        return r.s()
    if t == V_STRINGNAME:
        return r.s()
    if t == V_VEC2:
        return (r.f32(), r.f32()) if True else None
    if t in (V_RECT2,):
        return tuple(r.f32() for _ in range(4))
    if t == V_VEC3:
        return tuple(r.f32() for _ in range(3))
    if t == V_COLOR:
        return tuple(r.f32() for _ in range(4))
    if t == V_NODEPATH:
        # 简化：按 Godot 的 NodePath 二进制（name_count + strings + subname_count + ...）
        n = r.u32()
        for _ in range(n):
            r.s()
        m = r.u32()
        for _ in range(m):
            r.s()
        r.u32()  # absolute flag
        return '<nodepath>'
    if t == V_OBJECT:
        sub = r.u32()
        if sub == 1:      # external
            return 'Ext#%d' % r.u32()
        elif sub == 2:    # internal
            r.u64()
            return 'Int'
        else:
            return r.s()
    if t == V_DICT:
        n = r.u32()
        return {read_variant(r, depth + 1): read_variant(r, depth + 1) for _ in range(n)}
    if t == V_ARRAY:
        n = r.u32()
        return [read_variant(r, depth + 1) for _ in range(n)]
    if t in (V_PBYTE,):
        n = r.u32()
        v = r.d[r.p:r.p + n]
        r.p += n
        return '<%d bytes>' % n
    if t in (V_PINT32, V_PFLOAT32):
        n = r.u32()
        r.p += 4 * n
        return '<packed %d>' % n
    if t in (V_PINT64, V_PFLOAT64):
        n = r.u32()
        r.p += 8 * n
        return '<packed64 %d>' % n
    if t == V_PSTR:
        n = r.u32()
        return [r.s() for _ in range(n)]
    if t == V_PVEC3:
        n = r.u32()
        r.p += 12 * n
        return '<pvec3 %d>' % n
    if t == V_PVEC2:
        n = r.u32()
        r.p += 8 * n
        return '<pvec2 %d>' % n
    if t == V_PCOLOR:
        n = r.u32()
        r.p += 16 * n
        return '<pcolor %d>' % n
    raise ValueError('unknown variant type %d at %#x' % (t, r.p - 4))


def load_props(data, debug=False):
    d = data
    assert d[:4] == b'RSRC'
    r = Rd(d)
    r.p = 4
    r.u32()  # big_endian
    r.u32()  # use_real64
    r.u32(); r.u32(); r.u32()  # version
    # 找到属性名表：第一个属性名是 resource_local_to_scene
    i = d.find(b'resource_local_to_scene') - 4
    cnt = struct.unpack_from('<I', d, i - 4)[0]
    r.p = i
    names = [r.s() for _ in range(cnt)]
    if debug:
        print('  props=%d  table_end=%#x' % (len(names), r.p))
    # ext 资源
    next_ = r.u32()
    for _ in range(next_):
        r.s(); r.s(); r.u64()
    # int 资源
    nint = r.u32()
    internals = []
    for _ in range(nint):
        path = r.s()
        off = r.u64()
        internals.append((path, off))
    if debug:
        print('  ext=%d int=%d pos=%#x' % (next_, nint, r.p))
    return names, internals, r


def props_of(data, index=0, debug=False):
    names, internals, r = load_props(data, debug)
    if index >= len(internals):
        return {}
    prev = r.p
    r.p = internals[index][1]
    out = {}
    while r.p < len(data) - 3:
        try:
            idx = r.u32()
        except Exception:
            break
        if idx >= len(names):
            break
        if debug:
            print('   %-28s @%#x' % (names[idx], r.p))
        try:
            out[names[idx]] = read_variant(r)
        except Exception as e:
            if debug:
                print('    !! %s' % e)
            break
    r.p = prev
    return out


if __name__ == '__main__':
    sys.path.insert(0, __file__.rsplit('/', 1)[0])
    from pck_tool import Pck
    p = Pck(sys.argv[1])
    e = p.find(sys.argv[2])
    if not e:
        print('not found:', sys.argv[2])
        sys.exit(2)
    d = p.read(e)
    want = sys.argv[3:]
    props = props_of(d, 0, debug=('--debug' in want))
    if want:
        for k in want:
            print('%-24s = %r' % (k, props.get(k)))
    else:
        for k, v in props.items():
            print('%-30s = %r' % (k, v))
