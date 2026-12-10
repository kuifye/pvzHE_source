"""植物分页动画烘焙来源登记表的读取层。

`tools/plants_anim_sources.json` 是唯一权威：哪一批烘焙在哪、什么类型、
能不能重建、哪些角色要优先取它。`gen_plants_anim.py`（决定从哪棵树拷页）
与 `gen_plant_world_size.py`（读 catalog 还原 1 美术像素 = 1 世界单位）
都走这里，避免两边各维护一份路径列表，也避免再往脚本里塞角色白名单。

为什么要集中：2026-11-05 曾因为打包只认一份「只含 15 页攻击动画」的临
时目录，37 条攻击目录集体丢贴图；2026-11-07 又因为重建脚本 rmtree 了整棵
正式源，把 159 个没有 work 来源的角色目录删掉。两次都是「来源分散」造成
的静默丢素材，所以来源必须显式登记、可枚举、可校验。
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
REGISTRY = ROOT / 'tools/plants_anim_sources.json'

# kind -> 「有攻击动作 / 无攻击动作」时的取用次序
KIND_RANK_ATTACK = {'attack-bake': 0, 'multinode-bake': 0, 'idle-bake': 1, 'manual': 2}
KIND_RANK_IDLE = {'idle-bake': 0, 'multinode-bake': 0, 'attack-bake': 1, 'manual': 2}


def load():
    """返回登记表（path / catalog 已转成绝对 Path，缺失的目录标记 exists=False）。"""
    data = json.loads(REGISTRY.read_text(encoding='utf-8'))
    out = []
    for item in data.get('sources', []):
        entry = dict(item)
        entry['base'] = ROOT / item['path']
        entry['catalog_path'] = (ROOT / item['catalog']) if item.get('catalog') else None
        entry['exists'] = entry['base'].is_dir()
        out.append(entry)
    return out


def order_for(need_clips, entries=None):
    """按「有没有动作剪辑需求」给出取用次序；prefer 名单的角色提到最前。"""
    entries = entries if entries is not None else load()
    rank = KIND_RANK_ATTACK if need_clips else KIND_RANK_IDLE
    ordered = sorted(entries, key=lambda e: (rank.get(e['kind'], 9), e.get('priority', 500)))
    return ordered


def preferred(entries=None):
    """角色 -> 强制优先的来源（人工复核过的成对画布）。"""
    entries = entries if entries is not None else load()
    table = {}
    for e in entries:
        for name in e.get('prefer', []) or []:
            table[name] = e
    return table


def restorable_characters(entries=None):
    """所有能从某个来源重建出来的角色名（目录名，不是 Plant 前缀）。"""
    entries = entries if entries is not None else load()
    names = set()
    for e in entries:
        if not e['exists']:
            continue
        for child in e['base'].iterdir():
            if child.is_dir() and any(child.glob('*.png')):
                names.add(child.name)
    return names


def prunable_characters(entries=None):
    """可被 --prune 删除的角色：来源登记的 prunable=true 且确实能取到页。"""
    entries = entries if entries is not None else load()
    names = set()
    for e in entries:
        if not e['exists'] or not e.get('prunable', False):
            continue
        for child in e['base'].iterdir():
            if child.is_dir() and any(child.glob('*.png')):
                names.add(child.name)
    return names


def catalogs(entries=None):
    """按登记次序返回 [(来源条目, [catalog 条目...])]，供尺寸表读取缩放信息。"""
    out = []
    for e in (entries if entries is not None else load()):
        path = e['catalog_path']
        if not path or not path.is_file():
            continue
        try:
            rows = json.loads(path.read_text(encoding='utf-8'))
        except json.JSONDecodeError:
            continue
        if isinstance(rows, list):
            out.append((e, rows))
    return out
