# -*- coding: utf-8 -*-
"""dump 一个 .res 的全部对象（主资源 + 内嵌资源）。用法: python3 res_dump.py <file.res>"""
import sys, json
sys.path.insert(0, '/mnt/misc/pvzHE_psv/tools')
import godot_res4 as G

path = sys.argv[1]
pr = G.load_file(path)
print('script_cls:', pr.script_class, '| internals:', len(pr.int_resources))
for pth, rtype, props in pr.read_all():
    print('--- %-24s type=%-22s props=%d' % (pth, rtype, len(props)))
    for k, v in props.items():
        s = json.dumps(v, ensure_ascii=False)
        if len(s) > 220: s = s[:220] + ' ...'
        print('    %-30s %s' % (k, s))
