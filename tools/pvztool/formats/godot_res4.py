#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Godot 4 二进制资源 (.res) 完整解析器 —— 严格按引擎源码实现
参考: godot4/core/io/resource_format_binary.cpp  (GODOT 4.5)
      open()            L982  ~ L1118
      parse_variant()   L173  ~ L675
      _get_string()     L156
      _advance_padding()L103

用途: 从杂交版 pck 解出的 .res 里取回每个植物/僵尸的真实配置数值。
"""
import struct
import sys
import json

# ---- enum（与 resource_format_binary.cpp L45-101 完全一致）----
VARIANT_NIL = 1
VARIANT_BOOL = 2
VARIANT_INT = 3
VARIANT_FLOAT = 4
VARIANT_STRING = 5
VARIANT_VECTOR2 = 10
VARIANT_RECT2 = 11
VARIANT_VECTOR3 = 12
VARIANT_PLANE = 13
VARIANT_QUATERNION = 14
VARIANT_AABB = 15
VARIANT_BASIS = 16
VARIANT_TRANSFORM3D = 17
VARIANT_TRANSFORM2D = 18
VARIANT_COLOR = 20
VARIANT_NODE_PATH = 22
VARIANT_RID = 23
VARIANT_OBJECT = 24
VARIANT_INPUT_EVENT = 25
VARIANT_DICTIONARY = 26
VARIANT_ARRAY = 30
VARIANT_PACKED_BYTE_ARRAY = 31
VARIANT_PACKED_INT32_ARRAY = 32
VARIANT_PACKED_FLOAT32_ARRAY = 33
VARIANT_PACKED_STRING_ARRAY = 34
VARIANT_PACKED_VECTOR3_ARRAY = 35
VARIANT_PACKED_COLOR_ARRAY = 36
VARIANT_PACKED_VECTOR2_ARRAY = 37
VARIANT_INT64 = 40
VARIANT_DOUBLE = 41
VARIANT_CALLABLE = 42
VARIANT_SIGNAL = 43
VARIANT_STRING_NAME = 44
VARIANT_VECTOR2I = 45
VARIANT_RECT2I = 46
VARIANT_VECTOR3I = 47
VARIANT_PACKED_INT64_ARRAY = 48
VARIANT_PACKED_FLOAT64_ARRAY = 49
VARIANT_VECTOR4 = 50
VARIANT_VECTOR4I = 51
VARIANT_PROJECTION = 52
VARIANT_PACKED_VECTOR4_ARRAY = 53

OBJECT_EMPTY = 0
OBJECT_EXTERNAL_RESOURCE = 1
OBJECT_INTERNAL_RESOURCE = 2
OBJECT_EXTERNAL_RESOURCE_INDEX = 3

FORMAT_FLAG_NAMED_SCENE_IDS = 1
FORMAT_FLAG_UIDS = 2
FORMAT_FLAG_REAL_T_IS_DOUBLE = 4
FORMAT_FLAG_HAS_SCRIPT_CLASS = 8
RESERVED_FIELDS = 11


class Parser:
    def __init__(self, data):
        self.d = data
        self.p = 0
        self.real_is_double = False
        self.ver_format = 0
        self.big_endian = False
        self.string_table = []
        self.ext_resources = []
        self.int_resources = []

    # ---------- 基础读取 ----------
    def u8(self):
        v = self.d[self.p]
        self.p += 1
        return v

    def u16(self):
        v = struct.unpack_from('>H' if self.big_endian else '<H', self.d, self.p)[0]
        self.p += 2
        return v

    def u32(self):
        v = struct.unpack_from('>I' if self.big_endian else '<I', self.d, self.p)[0]
        self.p += 4
        return v

    def i32(self):
        v = struct.unpack_from('>i' if self.big_endian else '<i', self.d, self.p)[0]
        self.p += 4
        return v

    def u64(self):
        v = struct.unpack_from('>Q' if self.big_endian else '<Q', self.d, self.p)[0]
        self.p += 8
        return v

    def f32(self):
        v = struct.unpack_from('>f' if self.big_endian else '<f', self.d, self.p)[0]
        self.p += 4
        return v

    def f64(self):
        v = struct.unpack_from('>d' if self.big_endian else '<d', self.d, self.p)[0]
        self.p += 8
        return v

    def get_real(self):
        return self.f64() if self.real_is_double else self.f32()

    def advance_padding(self, ln):
        extra = 4 - (ln % 4)
        if extra < 4:
            self.p += extra

    def ustring(self):
        """资源格式里的字符串: u32 len(含结尾 NUL) + len 字节"""
        ln = self.u32()
        if ln == 0:
            return ''
        raw = self.d[self.p:self.p + ln]
        self.p += ln
        return raw.split(b'\x00', 1)[0].decode('utf-8', 'replace')

    def get_string(self):
        """_get_string(): 高位置 1 = 内联字符串，否则查字符串表"""
        idx = self.u32()
        if idx & 0x80000000:
            ln = idx & 0x7FFFFFFF
            if ln == 0:
                return ''
            raw = self.d[self.p:self.p + ln]
            self.p += ln
            return raw.split(b'\x00', 1)[0].decode('utf-8', 'replace')
        if idx >= len(self.string_table):
            raise ValueError('string index %d out of range (%d)' % (idx, len(self.string_table)))
        return self.string_table[idx]

    # ---------- 头部 ----------
    def open(self):
        d = self.d
        magic = d[:4]
        if magic == b'RSCC':
            raise NotImplementedError('压缩资源 (RSCC) 暂不支持')
        if magic != b'RSRC':
            raise ValueError('不是二进制资源: %r' % magic)
        self.p = 4
        self.big_endian = bool(self.u32())
        self.use_real64 = self.u32()
        self.ver_major = self.u32()
        self.ver_minor = self.u32()
        self.ver_format = self.u32()
        self.type = self.ustring()
        self.importmd_ofs = self.u64()
        flags = self.u32()
        self.real_is_double = bool(flags & FORMAT_FLAG_REAL_T_IS_DOUBLE)
        self.using_uids = bool(flags & FORMAT_FLAG_UIDS)
        self.using_named_scene_ids = bool(flags & FORMAT_FLAG_NAMED_SCENE_IDS)
        if self.using_uids:
            self.uid = self.u64()
        else:
            self.u64()
        self.script_class = ''
        if flags & FORMAT_FLAG_HAS_SCRIPT_CLASS:
            self.script_class = self.ustring()
        for _ in range(RESERVED_FIELDS):
            self.u32()

        n = self.u32()
        self.string_table = [self.ustring() for _ in range(n)]

        ne = self.u32()
        for _ in range(ne):
            t = self.ustring()
            path = self.ustring()
            uid = self.u64() if self.using_uids else None
            self.ext_resources.append({'type': t, 'path': path, 'uid': uid})

        ni = self.u32()
        for _ in range(ni):
            path = self.ustring()
            off = self.u64()
            self.int_resources.append({'path': path, 'offset': off})
        return self

    # ---------- parse_variant ----------
    def variant(self, depth=0):
        if depth > 64:
            raise ValueError('variant 嵌套过深')
        t = self.u32()
        if t == VARIANT_NIL:
            return None
        if t == VARIANT_BOOL:
            return bool(self.u32())
        if t == VARIANT_INT:
            return self.i32()
        if t == VARIANT_INT64:
            return struct.unpack('<q', struct.pack('<Q', self.u64()))[0]
        if t == VARIANT_FLOAT:
            return self.f32()
        if t == VARIANT_DOUBLE:
            return self.f64()
        if t == VARIANT_STRING:
            return self.ustring()
        if t == VARIANT_STRING_NAME:
            return self.ustring()
        if t == VARIANT_VECTOR2:
            return [self.get_real(), self.get_real()]
        if t == VARIANT_VECTOR2I:
            return [self.i32(), self.i32()]
        if t == VARIANT_VECTOR3:
            return [self.get_real(), self.get_real(), self.get_real()]
        if t == VARIANT_VECTOR3I:
            return [self.i32(), self.i32(), self.i32()]
        if t == VARIANT_VECTOR4:
            return [self.get_real() for _ in range(4)]
        if t == VARIANT_VECTOR4I:
            return [self.i32() for _ in range(4)]
        if t == VARIANT_RECT2:
            return [self.get_real() for _ in range(4)]
        if t == VARIANT_RECT2I:
            return [self.i32() for _ in range(4)]
        if t == VARIANT_PLANE:
            return [self.get_real() for _ in range(4)]
        if t == VARIANT_QUATERNION:
            return [self.get_real() for _ in range(4)]
        if t == VARIANT_AABB:
            return [self.get_real() for _ in range(6)]
        if t == VARIANT_BASIS:
            return [self.get_real() for _ in range(9)]
        if t == VARIANT_TRANSFORM3D:
            return [self.get_real() for _ in range(12)]
        if t == VARIANT_TRANSFORM2D:
            return [self.get_real() for _ in range(6)]
        if t == VARIANT_PROJECTION:
            return [self.get_real() for _ in range(16)]
        if t == VARIANT_COLOR:
            return [self.f32() for _ in range(4)]
        if t == VARIANT_NODE_PATH:
            name_count = self.u16()
            sub = self.u16()
            absolute = bool(sub & 0x8000)
            sub &= 0x7FFF
            if self.ver_format < 3:
                sub += 1
            names = [self.get_string() for _ in range(name_count)]
            subs = [self.get_string() for _ in range(sub)]
            return {'names': names, 'subnames': subs, 'absolute': absolute}
        if t == VARIANT_RID:
            return {'__rid__': self.u32()}
        if t == VARIANT_OBJECT:
            objtype = self.u32()
            if objtype == OBJECT_EMPTY:
                return None
            if objtype == OBJECT_INTERNAL_RESOURCE:
                idx = self.u32()
                return {'__internal__': idx}
            if objtype == OBJECT_EXTERNAL_RESOURCE:
                exttype = self.ustring()
                path = self.ustring()
                return {'__external__': {'type': exttype, 'path': path}}
            if objtype == OBJECT_EXTERNAL_RESOURCE_INDEX:
                return {'__external_index__': self.u32()}
            raise ValueError('未知 object 类型 %d' % objtype)
        if t == VARIANT_CALLABLE:
            return {'__callable__': True}
        if t == VARIANT_SIGNAL:
            return {'__signal__': True}
        if t == VARIANT_DICTIONARY:
            n = self.u32() & 0x7FFFFFFF
            out = {}
            for _ in range(n):
                k = self.variant(depth + 1)
                v = self.variant(depth + 1)
                out[json.dumps(k, ensure_ascii=False, sort_keys=True)] = v
            return {'__dict__': out}
        if t == VARIANT_ARRAY:
            n = self.u32() & 0x7FFFFFFF
            return [self.variant(depth + 1) for _ in range(n)]
        if t == VARIANT_PACKED_BYTE_ARRAY:
            n = self.u32()
            raw = self.d[self.p:self.p + n]
            self.p += n
            self.advance_padding(n)
            return {'__bytes__': len(raw)}
        if t == VARIANT_PACKED_INT32_ARRAY:
            n = self.u32()
            v = list(struct.unpack_from('<%di' % n, self.d, self.p))
            self.p += n * 4
            return v
        if t == VARIANT_PACKED_INT64_ARRAY:
            n = self.u32()
            v = list(struct.unpack_from('<%dq' % n, self.d, self.p))
            self.p += n * 8
            return v
        if t == VARIANT_PACKED_FLOAT32_ARRAY:
            n = self.u32()
            v = list(struct.unpack_from('<%df' % n, self.d, self.p))
            self.p += n * 4
            return v
        if t == VARIANT_PACKED_FLOAT64_ARRAY:
            n = self.u32()
            v = list(struct.unpack_from('<%dd' % n, self.d, self.p))
            self.p += n * 8
            return v
        if t == VARIANT_PACKED_STRING_ARRAY:
            n = self.u32()
            return [self.ustring() for _ in range(n)]
        if t == VARIANT_PACKED_VECTOR2_ARRAY:
            n = self.u32()
            v = [self.get_real() for _ in range(n * 2)]
            return [v[i * 2:i * 2 + 2] for i in range(n)]
        if t == VARIANT_PACKED_VECTOR3_ARRAY:
            n = self.u32()
            v = [self.get_real() for _ in range(n * 3)]
            return [v[i * 3:i * 3 + 3] for i in range(n)]
        if t == VARIANT_PACKED_VECTOR4_ARRAY:
            n = self.u32()
            v = [self.get_real() for _ in range(n * 4)]
            return [v[i * 4:i * 4 + 4] for i in range(n)]
        if t == VARIANT_PACKED_COLOR_ARRAY:
            n = self.u32()
            v = [self.f32() for _ in range(n * 4)]
            return [v[i * 4:i * 4 + 4] for i in range(n)]
        raise ValueError('未知 variant 类型 %d (offset %#x)' % (t, self.p - 4))

    # ---------- 主资源 ----------
    def read_main(self):
        if not self.int_resources:
            raise ValueError('没有内部资源表')
        off = self.int_resources[-1]['offset']
        self.p = off
        rtype = self.ustring()
        pc = self.u32()
        props = {}
        for i in range(pc):
            name = self.get_string()
            props[name] = self.variant()
        return rtype, props

    def read_all(self):
        """返回 [(类型, {属性}) ...]，最后一个为主资源"""
        out = []
        for ir in self.int_resources:
            self.p = ir['offset']
            rtype = self.ustring()
            pc = self.u32()
            props = {}
            ok = True
            for _ in range(pc):
                name = self.get_string()
                props[name] = self.variant()
            out.append((ir['path'], rtype, props))
        return out


def load_file(path):
    data = open(path, 'rb').read()
    pr = Parser(data)
    pr.open()
    return pr


def main():
    if len(sys.argv) < 2:
        print('usage: godot_res4.py <file.res> [--json out.json] [--only a,b,c]')
        return 1
    path = sys.argv[1]
    pr = load_file(path)
    rtype, props = pr.read_main()
    if '--dump' in sys.argv:
        print('type      :', rtype)
        print('script_cls:', pr.script_class)
        print('format    :', pr.ver_format, 'real64:', pr.real_is_double)
        print('strings   :', len(pr.string_table))
        print('ext       :', len(pr.ext_resources))
        print('internals :', len(pr.int_resources))
        print('props     :', len(props))
    if '--json' in sys.argv:
        out = sys.argv[sys.argv.index('--json') + 1]
        json.dump({'type': rtype, 'script_class': pr.script_class, 'props': props},
                  open(out, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote', out)
    for k, v in props.items():
        s = json.dumps(v, ensure_ascii=False)
        if len(s) > 160:
            s = s[:160] + ' ...'
        print('  %-34s %s' % (k, s))
    return 0


if __name__ == '__main__':
    sys.exit(main())
