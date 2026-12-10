# -*- coding: utf-8 -*-
"""三个校验脚本统一改用 tools/plant_table.py 的解析器"""
import io, re

# ---------- verify_v15.py ----------
p = 'tools/verify_v15.py'
s = io.open(p, encoding='utf-8').read()
# 删掉本地的 parse_plants 定义
m = re.search(r"def parse_plants\(path\):.*?\n    return rows\n", s, re.S)
if m:
    s = s[:m.start()] + "from plant_table import parse_plants  # 共用解析器\n\n\n" + s[m.end():]
    print(p, '已改用共用解析器')
io.open(p, 'w', encoding='utf-8').write(s)

# ---------- check_plant_table.py ----------
p = 'tools/check_plant_table.py'
s = io.open(p, encoding='utf-8').read()
m = re.search(r"def parse_plants\(path\):.*?\n    return rows\n", s, re.S)
if m:
    s = s[:m.start()] + "from plant_table import parse_plants  # 共用解析器\n\n\n" + s[m.end():]
    print(p, '已改用共用解析器')
io.open(p, 'w', encoding='utf-8').write(s)

# ---------- verify_v16.py ----------
p = 'tools/verify_v16.py'
s = io.open(p, encoding='utf-8').read()
m = re.search(r"def parse_plants\(path\):.*?\n    return rows\n", s, re.S)
if m:
    s = s[:m.start()] + "from plant_table import parse_plants  # 共用解析器\n\n\n" + s[m.end():]
    print(p, '已改用共用解析器')
# 字段名对齐：r['phys'] -> r['physiqueTypeFlags'], r['maskFlags'] 保持
s = s.replace("r['phys']", "r['physiqueTypeFlags']")
s = s.replace("r['maskFlags']", "r['maskFlags']")
s = s.replace("r['traj']", "r['trajectory']")
io.open(p, 'w', encoding='utf-8').write(s)
print('done')
