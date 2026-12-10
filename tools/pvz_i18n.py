# -*- coding: utf-8 -*-
"""pvz_i18n.py —— 离线查询杂交版的 Translate.zh.translation，不需要 godot。

背景
----
`Asset/Translate/Translate.csv` 在 pck 里编译成了 `Translate.zh.translation`
（类 `OptimizedTranslation`），是 RSRC 二进制 + smaz 压缩。原有流程靠 godot
跑 `work/fontdump/tr.gd` 反查，而本机/远端都没有 godot。本模块直接实现
Godot 的查表算法，只依赖 `pvztool.formats.godot_res4`。

算法（godot 4.3 core/string/optimized_translation.h/.cpp）
----------------------------------------------------------
    hash(d, s):  if d == 0: d = 0x1000193
                 for c in s: d = (d * 0x1000193) ^ c      # uint32 回绕
    get_message(key):
        p = hash_table[hash(0, key) % len(hash_table)]     # -1 => 未命中
        size = bucket_table[p]; func = bucket_table[p+1]
        h2 = hash(func, key)
        bucket_table[p+2 : p+2+4*size] 按 4 个 uint32 一组:
            (key_hash, str_offset, comp_size, uncomp_size)
        key_hash == h2 即命中；comp_size == uncomp_size 是明文，否则 smaz 压缩

实测：用 work/trans.tsv 里 945 条已知译文反查三元组，943 条自洽
（余 2 条是同文重复导致取错 key，非算法问题）。

用法
----
    python3 tools/pvz_i18n.py TOWERDEFENSE_ZOMBIE_RAKER_NAME
"""
import os
import sys
import types

_TOOLS = os.path.dirname(os.path.abspath(__file__))
if _TOOLS not in sys.path:
    sys.path.insert(0, _TOOLS)

M32 = 0xFFFFFFFF
_FNV = 0x1000193

ROOT = os.path.dirname(_TOOLS)
DEFAULT_RES = os.path.join(ROOT, "work", "fontdump", "Translate.zh.translation")
_RES4 = os.path.join(_TOOLS, "pvztool", "formats", "godot_res4.py")

# smaz 反查码本（godot thirdparty/misc/smaz.c: Smaz_rcb[254]）
SMAZ_RCB = [
    " ", "the", "e", "t", "a", "of", "o", "and", "i", "n", "s", "e ", "r", " th",
    " t", "in", "he", "th", "h", "he ", "to", "\r\n", "l", "s ", "d", " a", "an",
    "er", "c", " o", "d ", "on", " of", "re", "of ", "t ", ", ", "is", "u", "at",
    "   ", "n ", "or", "which", "f", "m", "as", "it", "that", "\n", "was", "en",
    "  ", " w", "es", " an", " i", "\r", "f ", "g", "p", "nd", " s", "nd ", "ed ",
    "w", "ed", "http://", "for", "te", "ing", "y ", "The", " c", "ti", "r ", "his",
    "st", " in", "ar", "nt", ",", " to", "y", "ng", " h", "with", "le", "al", "to ",
    "b", "ou", "be", "were", " b", "se", "o ", "ent", "ha", "ng ", "their", "\"",
    "hi", "from", " f", "in ", "de", "ion", "me", "v", ".", "ve", "all", "re ",
    "ri", "ro", "is ", "co", "f t", "are", "ea", ". ", "her", " m", "er ", " p",
    "es ", "by", "they", "di", "ra", "ic", "not", "s, ", "d t", "at ", "ce", "la",
    "h ", "ne", "as ", "tio", "on ", "n t", "io", "we", " a ", "om", ", a", "s o",
    "ur", "li", "ll", "ch", "had", "this", "e t", "g ", "e\r\n", " wh", "ere",
    " co", "e o", "a ", "us", " d", "ss", "\n\r\n", "\r\n\r", "=\"", " be", " e",
    "s a", "ma", "one", "t t", "or ", "but", "el", "so", "l ", "e s", "s,", "no",
    "ter", " wa", "iv", "ho", "e a", " r", "hat", "s t", "ns", "ch ", "wh", "tr",
    "ut", "/", "have", "ly ", "ta", " ha", " on", "tha", "-", " l", "ati", "en ",
    "pe", " re", "there", "ass", "si", " fo", "wa", "ec", "our", "who", "its", "z",
    "fo", "rs", ">", "ot", "un", "<", "im", "th ", "nc", "ate", "><", "ver", "ad",
    " we", "ly", "ee", " n", "id", " cl", "ac", "il", "</", "rt", " wi", "div",
    "e, ", " it", "whi", " ma", "ge", "x", "e c", "men", ".com",
]


def _load_res4_patched():
    """godot_res4 把 PackedByteArray 压成 {'__bytes__': 长度}，
    这里内存中把它换成真实字节，不动仓库里的原文件。"""
    src = open(_RES4, encoding="utf-8").read()
    old = "return {'__bytes__': len(raw)}"
    if old not in src:
        raise RuntimeError("godot_res4.py 的 PackedByteArray 分支变了，请更新 pvz_i18n")
    src = src.replace(old, "return {'__bytes__': bytes(raw)}", 1)
    mod = types.ModuleType("_g4_raw")
    mod.__file__ = _RES4
    exec(compile(src, _RES4, "exec"), mod.__dict__)
    return mod


def _hash(d, data):
    """godot OptimizedTranslation::hash(uint32_t, const char*)。"""
    if d == 0:
        d = _FNV
    for c in data:
        d = ((d * _FNV) & M32) ^ c
    return d


def smaz_decompress(buf):
    """godot smaz_decompress。中文基本走 verbatim(255)，但码本分支要留着。"""
    out = []
    i, n = 0, len(buf)
    while i < n:
        c = buf[i]
        if c == 254:
            if i + 1 >= n:
                break
            out.append(bytes([buf[i + 1]]))
            i += 2
        elif c == 255:
            if i + 1 >= n:
                break
            ln = buf[i + 1] + 1
            out.append(buf[i + 2:i + 2 + ln])
            i += 2 + ln
        else:
            out.append(SMAZ_RCB[c].encode("latin-1"))
            i += 1
    return b"".join(out)


class Translation:
    """解析后的 OptimizedTranslation，可反复查 key。"""

    def __init__(self, path=None):
        self.path = path or DEFAULT_RES
        g4 = _load_res4_patched()
        _, props = g4.load_file(self.path).read_main()
        self.ht = props["hash_table"]
        self.bt = props["bucket_table"]
        self.raw = props["strings"]["__bytes__"]
        self._cache = {}

    def get(self, key, default=None):
        if key in self._cache:
            return self._cache[key]
        b = key.encode("utf-8")
        p = self.ht[_hash(0, b) % len(self.ht)]
        val = default
        if p != -1:
            size = self.bt[p]
            func = self.bt[p + 1]
            h2 = _hash(func, b)
            for i in range(size):
                k, off, cs, us = self.bt[p + 2 + 4 * i:p + 2 + 4 * i + 4]
                if (k & M32) == h2:
                    buf = self.raw[off:off + cs]
                    txt = buf if cs == us else smaz_decompress(buf)
                    val = txt.decode("utf-8", "replace").replace("\x00", "")
                    break
        self._cache[key] = val
        return val


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    tr = Translation()
    for k in argv[1:]:
        print("%s\t%s" % (k, tr.get(k)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
