# -*- coding: utf-8 -*-
"""植物内禀属性解析器 v2 —— 解析全部 4 层配置，产出统一的元数据模型。

原作配置分层：
  1. TowerDefenseCharacterConfig（基类 40 字段）——费用/冷却/血量/网格/护盾/flag
  2. TowerDefensePlantConfig（植物共有 4 字段）
  3. TowerDefensePlant<Name>.cs（每株专有 backing field）
  4. ComponentSet（组件集）—— 真正的行为参数在这里：
       FireDefinition      -> fireNum / projectileName / catapultHeight / fireCheckList
       ProduceComponent    -> produceInterval / produceType / num
       MagnetComponent     -> checkRange / breakDownTime
       SquashComponent     -> 一次性砸击
       ChomperComponent    -> chewTime
       BloverComponent     -> blowLength / blowTime
       ChangeProjectile    -> 火/冰附加、trackToStraight
       SlotComponent       -> 花盆类槽位
       TanglekelpComponent -> 缠绕

输出 work/plant_attrs.json：每株植物的
  props   原始 .res 属性
  sub     C# 子类专有字段
  comp    组件集解析出的行为参数
  derive  归类后的能力标签
"""
import sys, os, json, re, glob, collections

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
import godot_res4

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
CS_DIR = 'resources/decompiled_src/pvz_src'

GRIDTYPE = {
    -1: 'ALL', 0: 'NOONE', 1: 'SOIL', 2: 'GROUND', 3: 'WATER', 4: 'AIR',
    5: 'LILYPAD', 6: 'POT', 7: 'SURROUND', 8: 'GRAVESTONE', 9: 'CRATER',
    10: 'BRICK', 11: 'ICECAP', 12: 'PLANT',
}

# 组件类型 -> 能力标签
COMP_TAGS = {
    'FireComponent': 'FIRE',
    'ProduceComponent': 'PRODUCE',
    'MagnetComponent': 'MAGNET',
    'SquashComponent': 'SQUASH',
    'ChomperComponent': 'CHOMPER',
    'BloverComponent': 'BLOVER',
    'ChangeProjectile': 'CHANGE_PROJ',
    'SlotComponent': 'SLOT',
    'TanglekelpComponent': 'TANGLEKELP',
    'CannonComponent': 'CANNON',
    'DancingComponent': 'DANCING',
    'ScaredComponent': 'SCARED',
    'WaterEnvironmentComponent': 'WATER_ENV',
    # 注：AttackComponent 的实际资源层名是 'Attack0_Definition'（见 v15b），
    # 不在 COMP_TAGS 里匹配，改由 has_attack 标志单独识别。
}


# fireMethodFlags 位定义（权威判据，来自 FireComponent.cs:3051-3055）
#   0x20 -> 追踪弹（GetProjectileInitialTrackTarget 选目标）
#   0x02 -> 抛射弹（FindCatapultTarget 找落点）
#   0x01 -> 普通直线
FLAG_TRACK = 0x20
FLAG_LOB = 0x02
FLAG_LINE = 0x01


def trajectory_of_flags(flags, projectile=None):
    """按 fireMethodFlags 判定弹道类型（照抄原作判定，不按名字猜）
    若 fireMethodFlags 缺失或为 0（组件集里没有这个字段），
    则按弹种名兜底：抛射类含 Catapult、追踪类含 Track，其余为直线。"""
    if flags is None:
        flags = 0
    flags = int(flags)
    if flags & FLAG_TRACK:
        return 'TRACK'
    if flags & FLAG_LOB:
        return 'LOB'
    if flags & FLAG_LINE:
        return 'LINE'
    # ---- 兜底：flags 未提供或为 0 时按弹种名判定 ----
    if projectile:
        pn = str(projectile)
        if 'Catapult' in pn:
            return 'LOB'
        if 'Track' in pn:
            return 'TRACK'
        return 'LINE'
    return 'NONE'


def io_open(p):
    import io
    return io.open(p, encoding='utf-8', errors='replace').read()


def parse_cs_defaults():
    out = {}
    for fn in ('TowerDefenseCharacterConfig.cs', 'TowerDefensePlantConfig.cs'):
        p = os.path.join(CS_DIR, fn)
        if not os.path.exists(p):
            continue
        s = io_open(p)
        for m in re.finditer(r'public\s+([\w<>\[\]\.]+)\s+(\w+)\s*=\s*([^;]+);', s):
            out[m.group(2)] = m.group(3).strip()
    return out


def parse_cs_subclasses():
    """所有 TowerDefensePlant*.cs 的专有 backing field"""
    table = {}
    for f in sorted(glob.glob(os.path.join(CS_DIR, 'TowerDefensePlant*.cs'))):
        cls = os.path.basename(f)[:-3]
        s = io_open(f)
        d = {}
        for m in re.finditer(r'private\s+([\w<>\[\]\.]+)\s+_(\w+)\s*=\s*([^;]+);', s):
            d[m.group(2)] = m.group(3).strip()
        if d:
            table[cls] = d
    return table


def num(v, default=None):
    """把 C# 字面量转成数字"""
    if v is None:
        return default
    if isinstance(v, (int, float)):
        return v
    s = str(v).strip()
    m = re.match(r'^-?[\d.]+', s)
    if m:
        try:
            f = float(m.group(0))
            return int(f) if f == int(f) and '.' not in m.group(0) else f
        except ValueError:
            pass
    return v


def parse_compset(path, p):
    """解析组件集 .res，返回 [(层名, {参数})]
    收集所有内嵌层，这样 fireMethodFlags / projectileName 等
    无论嵌在哪一层都能取到。
    另外：有些组件集把射击定义放在**外部资源**里
    （如 TowerDefensePlantThreePeaterGFireComponentDefinition.res），
    这些也要一并读进来，否则大蒜三线射手这类植物的多路参数会丢。"""
    out = []
    ext_paths = []
    try:
        pr = godot_res4.Parser(p.read(p.find(path)))
        pr.open()
        all_ = pr.read_all()
        # 记录外部依赖的组件定义
        for xr in pr.ext_resources:
            xp = xr.get('path') or ''
            # v15m：外部组件定义。原先只收含 'Component' 的，
            # 漏掉了 XxxExplodeDefinition（爆炸范围 explodeRange 在那里）。
            # 组件定义都以 .tres/.res 结尾，且在 Script/ 或 Asset/.../Scene/ 下。
            if xp.endswith('.tres') or xp.endswith('.res'):
                if '/Script/' in xp:
                    continue        # 脚本文件，不是资源
                ext_paths.append(xp)
    except Exception:
        return out

    def _add(tag, props):
        out.append((tag, props))

    for _p, rtype, props in all_:
        base = _p.split('/')[-1].replace('.tres', '').replace('.res', '')
        tag = base
        for ctype in COMP_TAGS:
            if base == ctype or base.startswith(ctype):
                tag = ctype
                break
        _add(tag, props)

    # 外部组件定义
    for xp in ext_paths:
        try:
            # res://Asset/... .tres  ->  pck 里是
            #   .godot/exported/gameplay/Asset/... .res
            rel = xp.replace('res://', '')
            cands = [
                '.godot/exported/gameplay/' + rel.replace('.tres', '.res'),
                '.godot/exported/gameplay/' + rel,
                rel.replace('.tres', '.res'),
                rel,
            ]
            e = None
            for cd in cands:
                e = p.find(cd)
                if e:
                    break
            if not e:
                continue
            epr = godot_res4.Parser(p.read(e))
            epr.open()
            for _p, rtype, props in epr.read_all():
                base = _p.split('/')[-1].replace('.tres', '').replace('.res', '')
                tag = base
                for ctype in COMP_TAGS:
                    if base == ctype or base.startswith(ctype):
                        tag = ctype
                        break
                # v15l：外部组件（如 ExplodeDefinition）不在 COMP_TAGS 里，
                # 但它们的 explodeRange 等参数同样重要 -> 保留原名并全部收下
                _add(tag, props)
                # v15r：外部 AabbShape2DResource 带攻击范围尺寸
                #   （大喷菇等「喷毒型」的范围在这里，不在内嵌 RectangleShape2D）
                if 'RectangleSize' in props:
                    _add('AttackShape', props)
        except Exception:
            continue
    return out


def main():
    p = Pck(PCK)
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))

    base_def = parse_cs_defaults()
    cs_table = parse_cs_subclasses()
    print('基类默认 %d 字段，C# 植物子类 %d 个' % (len(base_def), len(cs_table)))

    # 植物配置 .res
    cfg = [r for r in rows
           if '/Character/Plant/' in r['path']
           and r['path'].endswith('.res') and '/Config/' in r['path']]
    # 组件集：<PlantDir>/Scene/TowerDefensePlant<Name>ComponentSet.res
    compset = {}
    for r in rows:
        path = r['path']
        if path.endswith('ComponentSet.res') and '/Character/Plant/' in path:
            m = re.search(r'/Character/Plant/[^/]+/([^/]+)/Scene/', path)
            if m:
                compset[m.group(1)] = path

    print('植物 Config %d，组件集 %d' % (len(cfg), len(compset)))

    attrs = {}
    for r in cfg:
        try:
            pr = godot_res4.Parser(p.read(r)); pr.open(); t, props = pr.read_main()
        except Exception:
            continue
        name = props.get('name')
        if not name:
            continue
        base = name[5:] if name.startswith('Plant') else name
        cls = 'TowerDefensePlant' + base
        sub = cs_table.get(cls, {})

        # 组件集
        comps = parse_compset(compset[base], p) if base in compset else []
        comp_by_type = {}

        # ---- 多路发射信息 ----
        # 原作 FireComponent：
        #   fireProjectileList 有几个 = 同时打几路
        #   offsetLine = 相对自身行的偏移（-1/0/+1）
        #   checkAllLine = 是否搜索所有行（追踪/全向）
        n_shot = 0
        offset_lines = set()
        check_all_line = False
        for ctype, cprops in comps:
            if 'fireProjectileList' in cprops:
                v = cprops['fireProjectileList']
                if isinstance(v, list) and len(v) > n_shot:
                    n_shot = len(v)
            if 'offsetLine' in cprops:
                offset_lines.add(int(cprops['offsetLine']))
            if cprops.get('checkAllLine'):
                check_all_line = True
        for ctype, cprops in comps:
            comp_by_type.setdefault(ctype, cprops)
        # FireDefinition -> FireComponent（原作命名是 *Definition）
        for alias, real in (('FireDefinition', 'FireComponent'),
                            ('ProduceComponentDefinition', 'ProduceComponent'),
                            ('MagnetDefinition', 'MagnetComponent'),
                            ('SquashDefinition', 'SquashComponent'),
                            ('ChomperDefinition', 'ChomperComponent'),
                            ('BloverDefinition', 'BloverComponent')):
            if alias in comp_by_type and real not in comp_by_type:
                comp_by_type[real] = comp_by_type[alias]

        def val(k):
            v = props.get(k)
            if v is None:
                v = sub.get(k)
            if v is None:
                v = base_def.get(k)
            return v

        # ---- 射击参数（来自 FireDefinition）----
        fire = comp_by_type.get('FireComponent') or {}
        proj_name = props.get('projectileName') or sub.get('projectileName')
        fire_num = num(fire.get('fireNum'), num(val('fireNum'), 0))
        fire_iv = num(val('fireInterval'), 0)
        # FireComponent 内部的 projectileName（PeaShooter 里是 "Pea"）
        for ctype, cprops in comps:
            if 'projectileName' in cprops:
                proj_name = cprops['projectileName']
                break
            if ctype == 'FireComponent' and 'projectileName' in cprops:
                proj_name = cprops['projectileName']
        cat_h = None
        fire_flags = None
        # 同一株可能挂**多套** Fire 配置，fireMethodFlags 可以不同
        # （不只是换弹种）。取第一套会踩到「对空专用配置」：
        #   PlantPumpkinSun：0e40d flags=2(抛射)/collisionFlags=2(OFFGROUND)
        #                    26491 flags=5(直线)/collisionFlags=9(GROUND|GRID)
        # 生成表取到空中那套 -> trajectory=LOB，地面僵尸也被抛物线打。
        # 规则：多套且 flags 不一致时，优先选**能打地面**（collisionFlags & 1）
        # 的那套 —— 那是这株植物平时的开火方式，原作脚本里对空只是
        # airFirst 的附加分支。
        _fire_cfgs = []
        for ctype, cprops in comps:
            if 'catapultHeight' in cprops and cat_h is None:
                cat_h = num(cprops['catapultHeight'])
            if 'fireMethodFlags' in cprops:
                _fire_cfgs.append((int(cprops['fireMethodFlags']),
                                   int(cprops.get('collisionFlags') or 0)))
        if _fire_cfgs:
            fire_flags = _fire_cfgs[0][0]
            if len({f for f, _ in _fire_cfgs}) > 1:
                for f, cf in _fire_cfgs:
                    if cf & 1:          # TD_ZCOLL_GROUND
                        fire_flags = f
                        break
        # fireMethodFlags 可能在任意层内嵌资源里（如 FireComponentProjectileSingle）
        if fire_flags is None:
            for ctype, cprops in comps:
                if 'fireMethodFlags' in cprops:
                    fire_flags = int(cprops['fireMethodFlags'])
                    break
        # C# 里显式设置 fireMethodFlags 的（如 PlantGoldPea 强制 32=追踪）
        if fire_flags is None:
            _m = re.search(r'fireMethodFlags\s*=\s*(\d+)', sub.get('__src__', ''))
            if _m:
                fire_flags = int(_m.group(1))

        # ---- 产出参数 ----
        prod = comp_by_type.get('ProduceComponent') or {}
        prod_iv = num(val('produceInterval'), num(prod.get('produceInterval'), 0))
        prod_type = val('produceType') or prod.get('produceType')
        sun_num = num(val('sunNum'), num(prod.get('num'), 0))

        # ---- 网格类型 / 护盾 ----
        grid = props.get('plantGridType') or []
        if isinstance(grid, dict):
            grid = grid.get('__dict__', [])
        grid = [int(g) for g in grid] if isinstance(grid, (list, tuple)) else []

        cover = props.get('plantCover')
        if isinstance(cover, dict):
            cover = cover.get('__dict__', [])
        cover = list(cover) if isinstance(cover, (list, tuple)) else []
        cover_self = bool(props.get('plantCoverSelf'))
        cover_all = bool(props.get('plantCoverAll'))

        # ---- 网格槽位分类（v15）----
        # 原作 TowerDefenseCellInstance 用 slot 字典（key = PLANTGRIDTYPE）
        # 管理每个格子的 occupants：
        #   Init(): 对 cell.gridType 里每个类型建一个空槽
        #   CharacterAdd(): 植物按自己的 plantGridType 占用对应类型的槽；
        #                     若该类型的槽已被占用，且旧槽植物的
        #                     plantGridType 含新植物的 plantGridOverrideType，
        #                     则新植物「覆盖」旧植物。
        # 结论：同一格内「同类型」互斥，「不同类型」可共存
        #   例如 GROUND 槽只能有一个地面植物，但 AIR 槽的漂浮植物可与之共存。
        override = props.get('plantGridOverrideType')
        if isinstance(override, dict):
            override = override.get('__dict__')
        override = int(override) if isinstance(override, (int, float)) else 0

        # ---- 碰撞/啃食相关标志（v16）----
        # physiqueTypeFlags 用 CHARACTER_PHYSIQUE_TYPE 位掩码：
        #   NUT=1(有身体,僵尸会啃) POT=2 LILYPAD=4 COFFEE=8(漂浮)
        #   SPIKE=0x10(地刺,普通僵尸穿过) VASE=0x20 LIGHT=0x40 ...
        # 僵尸啃食判定（原作 CellInstance 附近）：
        #   (physiqueTypeFlags & 1) == 0 -> 不是食物
        #   damagePointIndex <= 1       -> 不是食物
        physique = num(props.get('physiqueTypeFlags'))
        if physique is None:
            physique = 0
        mask_flags = num(props.get('maskFlags'))
        if mask_flags is None:
            mask_flags = 1        # 基类默认值（CharacterConfig 构造）
        collision_flags = num(props.get('collisionFlags'))
        if collision_flags is None:
            collision_flags = 1    # 基类默认值

        # ---- 爆炸范围（ExplodeComponent）----
        # 原作 explodeRange = Vector2(1.5, 1.5)，单位是「格」。
        # 注：必须在能力标签段之前算好，下面要用。
        explode_range = None
        for ctype, cprops in comps:
            if 'explodeRange' in cprops:
                er = cprops['explodeRange']
                if isinstance(er, dict):
                    er = er.get('__dict__')
                if isinstance(er, (list, tuple)) and len(er) >= 2:
                    explode_range = (num(er[0]), num(er[1]))
                break
        # 爆炸伤害：
        #   1. 角色配置的 explosionHurt（部分植物单独配了，如尖刺 1000）
        #   2. 否则用 TowerDefenseCharacterEventExplodeHurt.num 默认值 1800
        #      （翻译表里写「1800（灰烬伤害）」，就是这个值）
        explode_hurt = num(props.get('explosionHurt')) or 0.0
        if explode_range and explode_hurt <= 0.0:
            explode_hurt = 1800.0

        # ---- 能力标签 ----
        flags = set()
        if 4 in grid:
            flags.add('FLOAT')
        if cover or cover_self or cover_all:
            flags.add('SHIELD')
        if prod_iv or prod_type:
            flags.add('PRODUCE')
        if fire_iv:
            flags.add('SHOOT')
        traj = trajectory_of_flags(fire_flags, proj_name)
        if fire_iv:
            flags.add('TRAJ_' + traj)
        if fire_flags is not None:
            flags.add('FMT_%d' % fire_flags)
        if props.get('extendGrid'):
            flags.add('EXTEND')
        if 3 in grid:
            flags.add('WATER')
        if 5 in grid:
            flags.add('LILYPAD')
        if 6 in grid:
            flags.add('POT')
        if props.get('elementFlags'):
            flags.add('ELEMENT')
        for ctype, cprops in comps:
            if ctype in COMP_TAGS:
                flags.add(COMP_TAGS[ctype])
            if ctype.endswith('Definition') and 'changeName' in cprops:
                flags.add('CHANGE_PROJ')
                if cprops.get('trackToStraight'):
                    flags.add('TRACK_TO_STRAIGHT')
                flags.add('CHANGE_' + str(cprops.get('changeName')).upper())
        # 磁力范围
        mag = comp_by_type.get('MagnetComponent') or {}
        if 'checkRange' in mag:
            flags.add('MAGNET_RANGE')

        # ---- v15：近战/范围攻击（AttackComponent）----
        # 原作忧郁菇类（GloomShroom / ButterGloomShroom）不走 FireComponent，
        # 而是 AttackComponent：attackType="Default"（默认类型），
        # 靠 checkShapeResources 定义一个矩形范围，周期性对范围内僵尸造成伤害。
        # AttackComponent 的参数分散在两层：
        #   'Attack0_Definition'                 -> attackType/attackInterval/checkAll
        #   'Attack0_RectangleShape2D_xxx'      -> size（碰撞形状尺寸）
        atk = {}
        shape = {}
        seg_len = None      # 喷毒型的线段形状长度（Attack0_SegmentShape2D.b）
        melee_dmg = None    # 喷毒型的伤害（Attack0_Resource_xxx.num）
        melee_check_line = None  # 范围攻击是否限行（None=默认不限行）
        for ctype, cprops in comps:
            if not ctype.startswith('Attack'):
                continue
            if 'attackType' in cprops:
                for k, v in cprops.items():
                    atk.setdefault(k, v)
            if 'size' in cprops:
                shape = cprops
            # 喷毒型：线段形状 b = [len, 0] 表示攻击距离
            if 'b' in cprops and 'SegmentShape2D' in ctype:
                bb = cprops['b']
                if isinstance(bb, dict):
                    bb = bb.get('__dict__')
                if isinstance(bb, (list, tuple)) and len(bb) >= 1:
                    seg_len = num(bb[0])
            # 喷毒型伤害：Attack0_Resource_xxx -> num
            # （该层同时带 damageFlags / damageKind 等字段）
            if 'num' in cprops and 'attackType' not in cprops:
                if melee_dmg is None:
                    melee_dmg = num(cprops['num'])
            # checkLine：范围攻击是否限制在自身行
            #   AttackComponent.TargetingChecksLine = checkLine && !UsesWorldSpaceSmash
            #   checkLine=false -> 搜索所有行 -> AOE
            if 'checkLine' in cprops and melee_check_line is None:
                melee_check_line = bool(cprops['checkLine'])
        melee_type = atk.get('attackType') or ''
        melee_iv = num(atk.get('attackInterval'))
        melee_base_iv = num(atk.get('attackIntervalBase'))
        # 缺省值：AttackComponentDefinition 的 attackIntervalBase = 1.5
        # （地刺这类「接触触发」型组件没写这个字段，用默认值）
        # 注意：只在**确实存在 AttackComponent** 时才用默认值，
        # 否则没有近战组件的植物会被误标成近战类。
        if isinstance(melee_type, str) and melee_type and \
                melee_iv is None and melee_base_iv is None:
            melee_iv = 1.5
            melee_base_iv = 1.5
        if isinstance(melee_type, str) and melee_type:
            flags.add('MELEE')
        if melee_type == 'Default':
            flags.add('MELEE_AREA')     # 范围喷毒（忧郁菇）
        elif melee_type == 'Eat':
            flags.add('MELEE_EAT')      # 啃食（大嘴/窝瓜）
        elif melee_type == 'Smash':
            flags.add('MELEE_SMASH')    # 碾压（窝瓜）
        # checkAll = True -> 攻击范围覆盖所有行
        if atk.get('checkAll'):
            flags.add('MELEE_ALL_ROW')
        # v16：地刺（SPIKE=0x10）与漂浮不可啃（COFFEE=8）
        if physique & 0x10:
            flags.add('SPIKE')
        if physique & 0x08:
            flags.add('NO_EAT')
        # 范围形状的尺寸（size = [宽, 高]）
        #   1) 内嵌 'Attack0_RectangleShape2D_xxx' 层的 size
        #   2) 外部 AabbShape2DResource 的 RectangleSize（大喷菇等）
        melee_size = shape.get('size')
        if isinstance(melee_size, dict):
            melee_size = melee_size.get('__dict__')
        melee_w = melee_h = None
        if isinstance(melee_size, (list, tuple)) and len(melee_size) >= 2:
            melee_w = num(melee_size[0])
            melee_h = num(melee_size[1])
        if melee_w is None:
            for ctype, cprops in comps:
                if ctype == 'AttackShape' and 'RectangleSize' in cprops:
                    rs = cprops['RectangleSize']
                    if isinstance(rs, dict):
                        rs = rs.get('__dict__')
                    if isinstance(rs, (list, tuple)) and len(rs) >= 2:
                        melee_w = num(rs[0])
                        melee_h = num(rs[1])
                    break
        # 喷毒型（SegmentShape2D）：攻击距离 = 线段长度
        if melee_w is None and seg_len is not None:
            melee_w = seg_len
            melee_h = seg_len

        # ---- 一次性植物（用完即消失）----
        # 原作里一次性植物分三类：
        #   SquashComponent  窝瓜类（跳起压死一只僵尸）
        #   ChomperComponent 大嘴类（嚼完吐出）
        #   BloverComponent  三叶草类（吹走一只）
        # 另有 ExplodeComponent（樱桃/寒冰炸弹等直接爆炸）
        if 'SQUASH' in flags:
            flags.add('ONESHOT')
        if 'CHOMPER' in flags:
            flags.add('ONESHOT')
        if 'BLOVER' in flags:
            flags.add('ONESHOT')
        # C# 类名含 Bomb/Mine/Squash/DoomShroom 等也属一次性
        if re.search(r'(Bomb|Mine|Squash|DoomShroom|Jalapeno|GarlicBomb)', base):
            flags.add('ONESHOT')
        # 爆炸伤害 > 0 说明有溅射范围（爆炸类）
        if (props.get('explosionHurt') or 0) > 0:
            flags.add('EXPLODE')
        # 有 explodeRange 的就是真爆炸类（樱桃/毁灭菇/土豆雷…）
        if explode_range:
            flags.add('EXPLODE')
            flags.add('ONESHOT')
        # 地雷类：collisionFlags 含 25（原作地雷标记）
        if (props.get('collisionFlags') or 0) == 25:
            flags.add('MINE')

        # ---- 死亡时触发效果 ----
        # 原作 deathCast = 死亡时施放的；ashScene = 灰烬特效场景
        if props.get('deathCast'):
            flags.add('DEATH_CAST')
        if props.get('deathPulse'):
            flags.add('DEATH_PULSE')
        if props.get('ashScene'):
            flags.add('ASH')
        # 灰烬类（ashes）：C# 类名含 Ash 或死亡时留灰烬
        if re.search(r'(Ash|Cinder)', base):
            flags.add('ASH')

        # ---- 多路发射标记 ----
        if n_shot > 1:
            flags.add('MULTI_SHOT')
        if check_all_line:
            flags.add('ALL_LINE')
        if offset_lines and (len(offset_lines) > 1 or
                             (offset_lines != {0})):
            flags.add('OFFSET_LINE')

        attrs[name] = {
            'name': name,
            'cls': cls,
            'props': props,
            'sub': sub,
            'comps': {k: v for k, v in comp_by_type.items()},
            'derive': {
                'gridType': grid,
                'gridTypeNames': [GRIDTYPE.get(g, str(g)) for g in grid],
                'flags': sorted(flags),
                'trajectory': traj,
                'projectile': proj_name,
                'fireInterval': fire_iv,
                'fireNum': fire_num,
                'catapultHeight': cat_h,
                'fireMethodFlags': fire_flags,
                'produceInterval': prod_iv,
                'produceType': prod_type,
                'sunNum': sun_num,
                'cover': cover,
                'coverSelf': cover_self,
                'coverAll': cover_all,
                'hitpoints': num(val('hitpoints'), 300),
                'cost': num(val('cost'), 100),
                'packetCooldown': num(val('packetCooldown'), 5),
                'magnetRange': num(mag.get('checkRange')),
                'meleeType': melee_type if isinstance(melee_type, str) else None,
                'meleeInterval': melee_iv if melee_iv is not None else melee_base_iv,
                'meleeWidth': melee_w,
                'meleeHeight': melee_h,
                'meleeDamage': melee_dmg,
                'meleeCheckLine': melee_check_line,
                'physiqueTypeFlags': int(physique),
                'maskFlags': int(mask_flags),
                'collisionFlags': int(collision_flags),
                'explodeRange': explode_range,
                'explodeHurt': explode_hurt,
                'gridOverride': override,
                'gridTypes': list(grid),
                'shotCount': n_shot,
                'offsetLines': sorted(offset_lines),
                'checkAllLine': check_all_line,
            },
        }

    print('解析到 %d 株\n' % len(attrs))

    stats = collections.Counter()
    cat = collections.defaultdict(list)
    for name, rec in attrs.items():
        for f in rec['derive']['flags']:
            stats[f] += 1
            cat[f].append(name)

    print('=== 能力标签统计 ===')
    for k, n in stats.most_common():
        print('  %-20s %3d 株' % (k, n))

    print('\n=== 弹道类型（会射击的）===')
    tj = collections.Counter(r['derive']['trajectory'] for r in attrs.values()
                             if r['derive']['fireInterval'])
    for k, n in tj.most_common():
        print('  %-8s %3d' % (k, n))

    print('\n=== 漂浮类 %d 株 ===' % stats['FLOAT'])
    for nm in cat['FLOAT']:
        d = attrs[nm]['derive']
        print('  %-26s %-16s pj=%-12s traj=%s'
              % (nm, ','.join(d['gridTypeNames']), d['projectile'] or '-', d['trajectory']))

    print('\n=== 护盾类 %d 株 ===' % stats['SHIELD'])
    for nm in cat['SHIELD']:
        d = attrs[nm]['derive']
        print('  %-26s self=%-5s cover=%s'
              % (nm, d['coverSelf'],
                 ','.join(d['cover']) if d['cover'] else '-'))

    json.dump(attrs, open('work/plant_attrs.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('\n-> work/plant_attrs.json（%d 株）' % len(attrs))


if __name__ == '__main__':
    main()
