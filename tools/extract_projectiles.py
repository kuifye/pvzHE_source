# -*- coding: utf-8 -*-
"""extract_projectiles.py v2 —— 全量弹丸配置抽取

教训（v1 的两个 bug）：
  1. SpikeDefault/SpikeTrack 的 name 字段都叫 "Spike"，按 name 合并把
     直线(5)/追踪(32) 两种 fireMethodFlags 混在一起 -> 每个文件单独一条。
  2. 官方索引 ProjectileResource.json 的键 = 文件名（SpikeDefault），
     不是 name 字段（Spike）-> 以文件名为键，name 字段作别名。

schema:
{ "_meta": {...},
  "SpikeDefault": {
      "fields":  { ...该文件全部标量字段（name 原样保留）... },
      "source":  "Asset/Config/Projectile/Spike/SpikeDefault.tres",
      "fired_by": [ {"source":..., "fields":{...覆盖}} ] },
  "_aliases": { "Spike": ["SpikeDefault","SpikeTrack"], ... } }
"""
import os, re, json, sys

ROOT = '/mnt/misc/pvzHE_psv/work/pck_extract'
OUT  = '/mnt/misc/pvzHE_psv/work/proj_db.json'
sys.path.insert(0, '/mnt/misc/pvzHE_psv/tools')
import godot_res4 as G

SCALAR = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+?)\s*$')

def parse_val(v):
    v = v.strip()
    if v.startswith('"') and v.endswith('"'):
        return v[1:-1]
    if v in ('true', 'false'):
        return (v == 'true')
    try:
        return int(v)
    except ValueError:
        pass
    try:
        return float(v)
    except ValueError:
        pass
    return None

def parse_tres(path):
    fields, ext_scenes = {}, []
    try:
        txt = open(path, encoding='utf-8', errors='replace').read()
    except Exception:
        return fields, ext_scenes
    in_res = False
    for line in txt.splitlines():
        line = line.strip()
        m = re.match(r'\[ext_resource\s+type="PackedScene".*?path="([^"]+)"', line)
        if m:
            ext_scenes.append(m.group(1).replace('res://', '')); continue
        if line.startswith('[resource]'):
            in_res = True; continue
        if line.startswith('['):
            in_res = False; continue
        if not in_res:
            continue
        m = SCALAR.match(line)
        if m:
            k, v = m.group(1), parse_val(m.group(2))
            if k.startswith('metadata') or k == 'script':
                continue
            if v is not None:
                fields.setdefault(k, v)
    return fields, ext_scenes

db = {}      # stem -> entry

def add_entry(stem, fields, source):
    e = db.setdefault(stem, {'fields': {}, 'source': source, 'fired_by': []})
    for k, v in fields.items():
        e['fields'].setdefault(k, v)   # 同一 stem 多来源（tres+res）时合并，res 不覆盖 tres
    return e

# ---------- A) 源树 .tres（权威） ----------
n_tres = 0
pdir = os.path.join(ROOT, 'Asset/Config/Projectile')
for dp, dn, fn in os.walk(pdir):
    for f in fn:
        if not f.endswith('.tres'):
            continue
        p = os.path.join(dp, f)
        fields, ext = parse_tres(p)
        fields.setdefault('name', f[:-5])
        if ext:
            fields.setdefault('scene', ext[0])
        add_entry(f[:-5], fields, os.path.relpath(p, ROOT))
        n_tres += 1

# ---------- B) 导出 .res（补漏：索引里有但源树没有的） ----------
n_res_g = 0
gdir = os.path.join(ROOT, '.godot/exported/gameplay/Asset/Config/Projectile')
for dp, dn, fn in os.walk(gdir):
    for f in fn:
        if not f.endswith('.res'):
            continue
        p = os.path.join(dp, f)
        try:
            pr = G.load_file(p)
        except Exception:
            continue
        stem = f[:-4]
        merged = {}
        for pth, rtype, d in pr.read_all():
            d = d or {}
            nm = d.get('name')
            if isinstance(nm, str) and nm:
                merged.setdefault('name', nm)
            for k, v in d.items():
                if isinstance(v, (int, float, bool, str)) \
                   and not k.startswith('metadata') and k != 'script':
                    merged.setdefault(k, v)
        add_entry(stem, merged, os.path.relpath(p, ROOT))
        n_res_g += 1

# ---------- C) 全 pck 引用（按 name 字段别名挂到 fired_by） ----------
aliases = {}
for stem, e in db.items():
    nm = e['fields'].get('name')
    if isinstance(nm, str) and nm:
        aliases.setdefault(nm, []).append(stem)

def prescan_hit(path):
    try:
        return b'projectileName' in open(path, 'rb').read()
    except Exception:
        return False

n_inst = 0
for dp, dn, fn in os.walk(ROOT):
    for f in fn:
        p = os.path.join(dp, f)
        rel = os.path.relpath(p, ROOT)
        if rel.startswith('Asset/Config/Projectile/'):
            continue
        if f.endswith('.res') and prescan_hit(p):
            try:
                pr = G.load_file(p)
            except Exception:
                continue
            for pth, rtype, d in pr.read_all():
                d = d or {}
                nm = d.get('projectileName')
                if not (isinstance(nm, str) and nm):
                    continue
                fields = {k: v for k, v in d.items()
                          if isinstance(v, (int, float, bool, str))
                          and not k.startswith('metadata') and k != 'script'}
                ref = {'source': rel, 'fields': fields}
                for stem in aliases.get(nm, []):
                    db[stem]['fired_by'].append(dict(ref))
                n_inst += 1
        elif f.endswith('.tres') and prescan_hit(p):
            fields, _ = parse_tres(p)
            # .tres 的引用在 sub_resource 里，上面 parse_tres 只取 [resource]；重扫全段
            try:
                txt = open(p, encoding='utf-8', errors='replace').read()
            except Exception:
                continue
            cur = {}
            blocks = []
            for line in txt.splitlines():
                line = line.strip()
                if line.startswith('['):
                    if cur: blocks.append(cur)
                    cur = {}
                    continue
                m = SCALAR.match(line)
                if m:
                    k, v = m.group(1), parse_val(m.group(2))
                    if v is not None:
                        cur[k] = v
            if cur: blocks.append(cur)
            for b in blocks:
                nm = b.get('projectileName')
                if not (isinstance(nm, str) and nm):
                    continue
                ref = {'source': rel, 'fields': {k: v for k, v in b.items() if k != 'projectileName'}}
                for stem in aliases.get(nm, []):
                    db[stem]['fired_by'].append(dict(ref))
                n_inst += 1

# 索引里有、pck extract 里没有配置文件的：占位入库，保证索引 100% 覆盖
idx_path0 = os.path.join(pdir, 'ProjectileResource.json')
idx0 = json.load(open(idx_path0, encoding='utf-8'))
n_index_only = 0
for k, uid in idx0.items():
    if k not in db:
        db[k] = {'fields': {'uid': uid, 'index_only': True},
                 'source': None, 'fired_by': [], 'n_fired_by': 0,
                 'note': 'ProjectileResource.json 有索引但 pck extract 无配置文件'}
        aliases.setdefault(k, [k])
        n_index_only += 1
print('index_only placeholders=%d' % n_index_only)
# ---------- 汇总 ----------
for e in db.values():
    e['n_fired_by'] = len(e['fired_by'])

meta = {
    'generator': 'tools/extract_projectiles.py',
    'src_tres': n_tres, 'exported_res': n_res_g,
    'fired_by_refs': n_inst, 'entries': len(db),
    'key': '文件名为键（与 ProjectileResource.json 索引一致）；name 字段是游戏内查找别名',
}
out = {'_meta': meta, '_aliases': {k: sorted(v) for k, v in sorted(aliases.items())}}
for k in sorted(db):
    out[k] = db[k]
json.dump(out, open(OUT, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)

print('tres=%d exported_res=%d fired_by_refs=%d entries=%d aliases=%d'
      % (n_tres, n_res_g, n_inst, len(db), len(aliases)))
idx_path = os.path.join(pdir, 'ProjectileResource.json')
idx = json.load(open(idx_path, encoding='utf-8'))
missing = [k for k in idx if k not in db]
print('index=%d missing_entries=%d' % (len(idx), len(missing)))
if missing:
    print('  missing:', ', '.join(sorted(missing)))

old = ['BossDaveJackMissile','FireCyber','FirePea','FirePeaBomb','FireZombiePea','Pea','FirePeaArmor','PeaArmor','FirePow']
print('old9 covered:', sum(1 for k in old if k in db or k in aliases), '/9')
for probe in ('SpikeDefault', 'SpikeTrack', 'PeaDefault'):
    e = db.get(probe)
    print(probe, '->', {k: e['fields'].get(k) for k in ('name','damageFlags','fireMethodFlags','collisionFlags','penetrateNum','catapultHeight')} if e else None,
          'fired_by=%d' % (e['n_fired_by'] if e else 0))
