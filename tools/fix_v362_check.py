#!/usr/bin/env python3
"""v367：启动阶段机多了一段 UI_SHELL，把 v362 校验的两处硬编码同步过来。
不放松口径：仍然要求「每个阶段推进后立刻 return」和「顺序不变」。"""
import os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
p = os.path.join(ROOT, "tools/check_v362_boot_preload.py")
t = open(p, "rb").read().decode("utf-8")
pairs = [
    ("    len(stage_incs) == 4\n", "    len(stage_incs) == 5\n"),
    ('    names = re.findall(r"BOOT_PRE_[A-Z]+", enum_m.group(1))',
     '    names = re.findall(r"BOOT_PRE_[A-Z_]+", enum_m.group(1))'),
    ('        names == ["BOOT_PRE_RENDER", "BOOT_PRE_ZSPRITE", "BOOT_PRE_APP",\n'
     '                  "BOOT_PRE_AUDIO", "BOOT_PRE_DONE"],',
     '        names == ["BOOT_PRE_RENDER", "BOOT_PRE_ZSPRITE", "BOOT_PRE_APP",\n'
     '                  "BOOT_PRE_AUDIO", "BOOT_PRE_UI_SHELL", "BOOT_PRE_DONE"],'),
]
for old, new in pairs:
    if t.count(old) != 1:
        raise SystemExit("anchor %r matched %d" % (old, t.count(old)))
    t = t.replace(old, new, 1)
open(p, "wb").write(t.encode("utf-8"))
print("check_v362_boot_preload.py updated")
