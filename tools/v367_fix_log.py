#!/usr/bin/env python3
"""修复 v367 日志行：heredoc 把 \\n 展开成了真实换行，C 字符串断行。"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
path = os.path.join(ROOT, "native/src/main.c")
data = open(path, "rb").read().decode("utf-8")
bad = "elapsed_ms=%llu\n\","
good = "elapsed_ms=%llu\\n\","
count = data.count(bad)
if count != 1:
    raise SystemExit("anchor matched %d times" % count)
open(path, "wb").write(data.replace(bad, good, 1).encode("utf-8"))
print("fixed main.c log line")
