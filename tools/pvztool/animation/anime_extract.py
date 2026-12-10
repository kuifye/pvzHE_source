#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
anime_extract.py — 把杂交版 AdobeAnimate 动画资源抽成 PSV 能用的精灵图。

原理
----
每个角色在 pck 里有一个 AdobeAnimateData (.res)：
  frameRate / frameMax
  frameOffsets / frameCounts  每帧包含哪些 slice
  sliceMediaIds               该 slice 用哪张媒体 (-> mediaRects)
  sliceLayerIds              该 slice 在共享图集(AdobeAnimateVisualTextureArray)的第几层
  sliceDrawOrders            同帧内叠放顺序
  sliceTransforms            2D 仿射 (a,b,c,d,tx,ty)：媒体局部坐标 -> 舞台坐标
  sliceAlpha                 透明度
  events                     逐帧事件（射击/落地等触发点）
  clips                      { 名称: [起帧, 止帧] }
  mediaDictionary / layerDictionary   调试用

共享图集是一个 20 层 × 2048×2048 的 .ctexarray (GSTL)，所有角色媒体都打在里面。
本工具：
  1. 懒解码图集各层 (PIL RGBA) 并缓存；
  2. 解析每个角色 .res；
  3. 解析所有帧的切片包围盒，得到该角色统一舞台坐标系（原点对齐，脚底居中为锚点）；
  4. 把每个 clip 的每一帧烤成 PNG，横向拼成精灵条 (sprite strip)；
  5. 输出清单 JSON，供原生 C 引擎（vita2d Sprite{frames} + draw_sprite_center）直接加载。

输出目录结构
  <out>/<CharName>/<CharName>_<Clip>.png    每个 clip 一条横条
  <out>/<CharName>/manifest.json           该角色清单（含锚点/帧率/每帧尺寸）
  <out>/_index.json                         总索引

用法
  python anime_extract.py list-chars [--pck PCK] [--limit N]
  python anime_extract.py char  <CharName> [--pck PCK] [--atlas ATLAS] [--out OUT] [--trim]
  python anime_extract.py run   [--pck PCK] [--atlas ATLAS] [--out OUT] [--limit N] [--type plant|zombie]
"""
import sys, os, json, math, argparse, time, re

from pvztool.paths import ROOT, default_pck
from pvztool.formats.pck_tool import Pck
from pvztool.formats import godot_res4
from pvztool.formats.ctex_dump import decode_array, decode_ctex
from PIL import Image, ImageChops
from pvztool.formats.parse_manifest import extract_array, parse_keys, parse_ints, parse_rects

DEFAULT_PCK = str(default_pck())
DEFAULT_ATLAS = ".godot/imported/AdobeAnimateVisualTextureArray.png-8715e364d35f68768e479fefe3c2387b.s3tc.ctexarray"
DEFAULT_MANIFEST = "addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres"

# 护甲预置图层名：base 僵尸的动画里就画着路障/铁桶/铁门，
# 运行时由 ArmorVisualComponent 按僵尸的护甲列表 SetFliters(open=True) 才显示。
# 来源：CharacterArmorData.fliterAllDictionary = {'Cone':['anim_cone'],
#       'Bucket':['anim_bucket'], 'Screendoor':['anim_screendoor'], 'Axe':['axe'], ...}
# 注意 Helmet/BlackHelmet/SpecialHelmet 的 fliter 是空（走 Media 替换/Sprite 挂载），
# 所以 anim_helmet/anim_shell 这类图层不能一律当护甲关掉（橄榄球头盔就是本体）。
ARMOR_LAYER_NAMES = ('anim_cone', 'anim_bucket', 'anim_screendoor', 'axe')

# 水域专用图层：TowerDefenseZombie.RefreshWaterLineVisualLayers 只在
# MapLineHasType(gridPos.Y, WATER) 为真时打开；陆地关着。
WATER_LAYER_NAMES = ('zombie_duckytube', 'zombie_duckytube_inwater')

# 头部图层：植物变体僵尸（ZombieNormalPeaShooter 等）需要「无头身体」再套植物，
# 关掉这些就只剩身体/脖子，植物头贴上去才不会露出僵尸脸。
# 各章节/各僵尸的头部图层命名很不统一（Zombie_head、Zombie_imp_head、
# anim_head_lips、zombie_football_helmet、hat、Zombie_digger_hardhat ...），
# 所以按「精确名 + 后缀 + 排除前缀」三层判断，见 is_head_layer()。
HEAD_LAYER_NAMES = ('anim_head1', 'anim_head2', 'anim_hair', 'anim_tongue',
                    'Zombie_mustache', 'Zombie_head', 'Zombie_jaw', 'hat')
HEAD_LAYER_SUFFIX = ('_head', '_head1', '_head2', '_head_jaw', '_head_eye',
                     '_head_eye1', '_head_lips', '_head_snorkle', '_head_glasses',
                     '_jaw', '_hair', '_mustache', '_tongue', '_helmet', '_hardhat',
                     '_beanie', '_glasses', '_eyebrow', '_cap', '_mask')
# 肩上小丑（大僵尸）不算头，别一刀切掉。
HEAD_LAYER_SKIP_PREFIX = ('zombie_imp_', 'zombie_bungi')

# 「手臂」图层：普通僵尸的胳膊被打掉时，整条手臂都必须摘掉。
# 实测（ZombieNormal Walk1 首帧差分）三条手臂分在三个图层组里：
#   Zombie_flaghand(4)                    -> 前伸的握拳手（画面最显眼，x 76~94）
#   Zombie_outerarm_upper/lower/hand      -> 胸前垂下的那条（x 117~140）
#   anim_innerarm1/2/3                    -> 夹在中间的远侧臂（x 108~125，被躯干挡掉大半）
# 只关 outer 的话前伸的手还在，观感就是「胳膊没掉」。
# 铁门僵尸的 Zombie_outerarm_screendoor（门框那条）不算：那是护甲部件，
# 由 anim_screendoor 一起管。
ARM_LAYER_SUFFIX = ('_outerarm_upper', '_outerarm_lower', '_outerarm_hand',
                    '_innerarm1', '_innerarm2', '_innerarm3')
ARM_LAYER_EXTRA = ('zombie_flaghand',)
# 单张「胳膊碎片」只取胸前那条完整手臂（袖子+手，约 23x62），
# 它是要飞出去的那块；把三组并起来裁会变成一大坨。
ARM_PIECE_SUFFIX = ('_outerarm_upper', '_outerarm_lower', '_outerarm_hand')


def is_arm_layer(name):
    n = name.strip('"').lower()
    if 'screendoor' in n:
        return False
    if n in ARM_LAYER_EXTRA:
        return True
    return any(n.endswith(s) for s in ARM_LAYER_SUFFIX)


def is_arm_piece(name):
    n = name.strip('"').lower()
    if 'screendoor' in n:
        return False
    return any(n.endswith(s) for s in ARM_PIECE_SUFFIX)

# 个别僵尸的头部图层名不符合任何通用规则，单独补。
HEAD_LAYER_EXTRA = {
    'ZombieGargantuar': ('anim_gargantuar', 'Zombie_gargantua_jaw'),
    'ZombieZamboni': ('Zombie_zambonidriver_mullet2',),
    'ZombieZamboniIce': ('Zombie_zambonidriver_mullet2',),
}


def is_head_layer(name, char_name=''):
    n = name.strip('"')
    low = n.lower()
    if low.startswith(HEAD_LAYER_SKIP_PREFIX):
        return False
    if n in HEAD_LAYER_NAMES:
        return True
    if n in HEAD_LAYER_EXTRA.get(char_name, ()):
        return True
    return any(low.endswith(s) for s in HEAD_LAYER_SUFFIX)



class GlobalAtlasManifest:
    """全局图集 manifest = 媒体 -> 图集真值映射。

    运行时（AdobeAnimateDefinitionCache）会用这里的 MediaRects / MediaAtlasPages
    **覆盖** .res 里同名但可疑的字段。所以定位图集必须用本类，而非 .res 的
    mediaRects / sliceLayerIds（后者只是 Adobe 时间线层/depth）。

    索引方式：每个角色 .res 的 animeFile 对应 SourceKeys 里一个 source，
    该 source 的媒体在全局数组里的区间是 [SourceStarts[i], SourceStarts[i]+SourceCounts[i])。
    第 mediaId 张媒体的真矩形 = MediaRects[start+mediaId]，
    真图集层 = MediaAtlasPages[start+mediaId]。
    """
    def __init__(self, raw_text):
        self.source_keys = parse_keys(extract_array(raw_text, 'SourceKeys'))
        self.source_starts = parse_ints(extract_array(raw_text, 'SourceStarts'))
        self.source_counts = parse_ints(extract_array(raw_text, 'SourceCounts'))
        self.media_atlas_pages = parse_ints(extract_array(raw_text, 'MediaAtlasPages'))
        self.media_rects = parse_rects(extract_array(raw_text, 'MediaRects'))
        self.by_key = {}
        for i, k in enumerate(self.source_keys):
            self.by_key[k] = i

    def resolve(self, anime_file):
        """返回 (start, count, rects, pages)，anime_file 不在表中则返回 None。"""
        if not anime_file:
            return None
        i = self.by_key.get(anime_file)
        if i is None:
            # 容错：去掉 res:// 前缀再试
            alt = anime_file[6:] if anime_file.startswith('res://') else 'res://' + anime_file
            i = self.by_key.get(alt)
        if i is None:
            return None
        s = self.source_starts[i]; c = self.source_counts[i]
        rects = [self.media_rects[s + m] for m in range(c)]
        pages = [self.media_atlas_pages[s + m] for m in range(c)]
        return s, c, rects, pages


class Atlas:
    """懒解码的共享图集（20 层 × 2048×2048）。"""
    def __init__(self, raw):
        self.raw = raw
        self.cache = {}
        self.meta = None
    def layer(self, i):
        if i not in self.cache:
            img, meta = decode_array(self.raw, i)
            self.cache[i] = img.convert('RGBA')
            if self.meta is None:
                self.meta = meta
        return self.cache[i]
    def loaded(self):
        return len(self.cache)


def detect_fill_media(atlas, rects, pages):
    """检测并返回「纯蓝填充块」mediaId 集合（相对索引）。

    Godot 图集打包器会对 Adobe Animate 的「地面参考层」（如 Ground.png）
    等空内容 media 填充统一占位色 #5A6EE1 ≈ RGB(90,110,225)，且 alpha=255。
    这些填充块不是真实贴图，原作运行时本不该显示（其 slice 被正常图层覆盖），
    但离线烘焙若直接采样会把僵尸下半身画成蓝色方块。

    判据（足够保守，避免误杀真实贴图）：
      - media 内容近纯色（RGB 标准差很小）；
      - 主色接近 (90,110,225)；
      - alpha 接近不透明（>250）。
    满足以上三点的 media 即为填充块，返回其相对索引集合。
    """
    skip = set()
    if not rects or not pages:
        return skip
    import numpy as np
    for m in range(len(rects)):
        rx, ry, rw, rh = rects[m]
        if rw <= 0 or rh <= 0:
            continue
        layer = int(pages[m])
        try:
            src = atlas.layer(layer)
        except Exception:
            continue
        aw, ah = src.size
        ix, iy = int(math.floor(rx)), int(math.floor(ry))
        if ix < 0 or iy < 0 or ix >= aw or iy >= ah:
            continue
        iw = min(int(math.ceil(rx + rw)) - ix, aw - ix)
        ih = min(int(math.ceil(ry + rh)) - iy, ah - iy)
        if iw <= 0 or ih <= 0:
            continue
        crop = src.crop((ix, iy, ix + iw, iy + ih))
        arr = np.asarray(crop, dtype=np.float32)  # (ih, iw, 4)
        rgb = arr[:, :, :3].reshape(-1, 3)
        if rgb.shape[0] == 0:
            continue
        # 近纯色判定
        std = rgb.std(axis=0).mean()
        if std >= 8.0:
            continue
        mean = rgb.mean(axis=0)
        a = arr[:, :, 3].mean()
        if (abs(mean[0] - 90.0) < 10.0 and abs(mean[1] - 110.0) < 10.0
                and abs(mean[2] - 225.0) < 10.0 and a > 250.0):
            skip.add(m)
    return skip


# ---------- 解析 .res ----------
def parse_res(raw):
    pr = godot_res4.Parser(raw)
    pr.open()
    rtype, props = pr.read_main()
    return props


def damage_point_cfgs(pck, char_name):
    """读角色的 DamagePoint 配置（原作「掉胳膊 / 掉头」的真正数据来源）。

    原作不是简单关图层：
      ZombieNormalDamagePointArm.res:
        damagePointName      = "Arm"
        animeFliterClose     = "Zombie_outerarm_hand&Zombie_outerarm_lower&Zombie_outerarm_screendoor"
        replaceMediaName     = "Zombie_outerarm_upper.png"
        replaceMediaTexturePath = "res://.../Zombie_outerarm_upper2.png"
      ZombieNormalDamagePointHead.res:
        damagePointName      = "Head"
        damagePersontage     = 0.0            <- 血量归零才掉头（不是半血）
        animeFliterClose     = "anim_head1&anim_head2&anim_hair&anim_tongue"

    也就是「掉胳膊 = 关小臂/手 + 把上臂的媒体换成断口贴图」，
    「掉头 = 关头部几层」。断口贴图是现成素材（袖子 + 白骨截面），
    自己把整条手臂关掉会在肩膀留个空洞，观感完全不同。
    返回 {点名字: {...}}。
    """
    out = {}
    pre = char_name + 'DamagePoint'
    for e in pck.entries:
        p = e['path']
        base = os.path.basename(p)
        if not base.startswith(pre) or not base.endswith('.res'):
            continue
        if '/DamagePoint/' not in p:
            continue
        try:
            pr = parse_res(pck.read(e))
        except Exception:
            continue
        nm = str(pr.get('damagePointName') or '').strip('"')
        if not nm:
            continue
        close = str(pr.get('animeFliterClose') or '').strip('"')
        out[nm] = {
            'close': [x.strip() for x in close.split('&') if x.strip()],
            'media_name': str(pr.get('replaceMediaName') or '').strip('"') or None,
            'media_path': str(pr.get('replaceMediaTexturePath') or '').strip('"') or None,
            'percentage': pr.get('damagePersontage'),
        }
    return out


def media_image(pck, tex_path):
    """按 replaceMediaTexturePath 取断口贴图。

    res://Asset/AtlasSource/.../Zombie_outerarm_upper2.png 这种原图不在包里，
    包里只有 Godot 导入产物 .godot/imported/<同名>-<hash>.ctex，解码它即可。
    """
    if not tex_path:
        return None
    base = tex_path.rsplit('/', 1)[-1]
    for e in pck.entries:
        p = e['path']
        if not p.startswith('.godot/imported/'):
            continue
        b = os.path.basename(p)
        if b.startswith(base + '-') and b.endswith('.ctex'):
            try:
                img, _ = decode_ctex(pck.read(e))
                return img.convert('RGBA')
            except Exception:
                return None
    return None


def render_detached_piece(props, atlas, frame_idx, rects, pages,
                          ox, oy, cw, ch, layers, skip_media=None,
                          drop_layers=None, media_override=None):
    """Render selected original layers, including pixels occluded by the body.

    The bounding box is in the same canvas coordinates as the body strip.
    This preserves the existing manifest/runtime contract; it does not infer
    missing layers or claim that a selected pose matches every detach frame.
    """
    if not layers:
        return None
    if props.get("sliceLayerIds") is None:
        raise ValueError("Detached parts require explicit sliceLayerIds")
    image = raster_frame(props, atlas, frame_idx, rects, pages, ox, oy, cw, ch,
                         skip_media, drop_layers=drop_layers,
                         only_layers=set(layers), media_override=media_override)
    if image is None:
        return None
    box = image.getchannel('A').getbbox()
    return (image.crop(box), box) if box else None


def diff_piece(base_img, removed_img):
    """从「完整帧」里减掉「缺部件帧」，得到被摘掉的部件像素。

    Legacy diagnostic only: opaque body pixels hide overlapping limb pixels
    in this difference. Do not use it to generate detached parts.
    """
    if base_img is None or removed_img is None:
        return None
    a = base_img.convert('RGBA')
    r = removed_img.convert('RGBA')
    if a.size != r.size:
        return None
    alpha = ImageChops.subtract(a.getchannel('A'), r.getchannel('A'))
    bb = alpha.getbbox()
    if not bb:
        return None
    out = a.copy()
    out.putalpha(alpha)
    return out.crop(bb), bb


def get_clips(props):
    d = props.get('clips', {})
    if isinstance(d, dict) and '__dict__' in d:
        d = d['__dict__']
    out = {}
    for k, v in d.items():
        # key 形如 '"BodyIdle"'
        name = k.strip('"')
        if isinstance(v, (list, tuple)) and len(v) == 2:
            out[name] = (int(v[0]), int(v[1]))
    return out


def layer_masks(props, character=''):
    """按 layerDictionary 算出「陆地默认关闭的图层」和「护甲名 -> 图层 id」。

    原作运行时这些图层是关着的，靠组件按状态打开（我们离线烘焙必须自己关，
    否则会把所有可切换图层一次性叠出来）：
      1) 护甲层：ArmorVisualComponent 按僵尸护甲列表 SetFliters(open=True)，
         fliterAllDictionary 里明确写了 'Cone'->['anim_cone'] 等。
      2) 水域层：TowerDefenseZombie.RefreshWaterLineVisualLayers 只在
         `MapLineHasType(gridPos.Y, WATER)` 为真时打开 —— 陆地必须关，
         否则普通僵尸会穿着游泳圈、拖着一串水花。
    返回 (drop_layer_ids:set, armor_name->layer_id:dict)。
    """
    ld = props.get('layerDictionary')
    d = ld.get('__dict__', ld) if isinstance(ld, dict) else ld
    drop = set(); armor = {}
    if not d:
        return drop, armor
    names = {k.strip('"'): int(v) for k, v in d.items()}
    for kn, lid in names.items():
        low = kn.lower()
        if kn in ARMOR_LAYER_NAMES:
            drop.add(lid); armor[kn] = lid
        elif 'whitewater' in low or (low in WATER_LAYER_NAMES and character != 'ZombieDuckRider'):
            drop.add(lid)

    # ---- 巨人模板遗留的装饰层（v57）----
    # 杂交版所有巨人都来自同一套 Animate 源文件（layerDictionary 里带着
    # Zombie_gargantua_body1/innerarm_*/trashcan 这一整套），模板里同时预置了
    # **普通僵尸的头（anim_head1）** 和 **橄榄球僵尸头盔** 这类「可切换装饰层」——
    # 原作靠 ArmorVisualComponent.SetFliters 按变体打开，默认全关。
    # 我们离线烘焙必须自己关掉，否则巨人会「长着两个头」（自己的大头 +
    # 模板里的普通僵尸小头），头上还平白多一顶橄榄球头盔。
    #
    # 判据：出现巨人专属图层（Zombie_gargantua_body* / anim_gargantuar）
    # 即认为这是巨人模板 —— 普通僵尸、小鬼、女巫等没有这些层，不受影响。
    #
    # 例外：**橄榄球巨人**（ZombieFootballGargantuar*）自带专属头盔层
    # Zombie_football_gargantuar_helmet，它的脸就是 anim_head1（被头盔罩住），
    # 这时不能丢 anim_head1，只丢模板遗留的普通橄榄球头盔。
    low2id = {k.lower(): v for k, v in names.items()}
    is_garg = any(k.startswith('Zombie_gargantua_body') for k in names) \
        or 'anim_gargantuar' in names
    if is_garg:
        has_own_helmet = 'zombie_football_gargantuar_helmet' in low2id
        # These variants use anim_head1 for their actual head.  Applying the
        # generic template rule to them removes the head in the game.
        head_is_required = character in {
            'ZombieBackupGargantuar', 'ZombieDiscoGargantuar',
            'ZombieGargantuarDiamond', 'ZombieGargantuarDigger',
            'ZombieGargantuarGD', 'ZombieGargantuarPaper', 'ZombieGargantuarZamboni',
            'ZombieGargantuarZamboniRedEyes',
        }
        if not has_own_helmet and not head_is_required:
            for kn in ('anim_head1', 'anim_head2'):
                if kn in low2id:
                    drop.add(low2id[kn])
        for kn in ('zombie_football_helmet',):
            if kn in low2id:
                drop.add(low2id[kn])
    return drop, armor


def slice_iter(props, frame_idx, pages, skip_media=None, drop_layers=None, only_layers=None):
    """yield (mediaId, page, layerId, drawOrder, transform, alpha) for one frame.

    page 来自全局图集 manifest 的 pages[mediaId] —— **它只是纹理页号，
    跟前后遮挡毫无关系**，绝不能拿来当排序键（早期版本就是用
    (page, order) 排序，导致橄榄球僵尸的头被球衣盖住：它三个 upperbody
    切片恰好落在 atlas 第 11 页，被排到最后画在脑袋上）。

    layerId / drawOrder 才是运行时 AdobeAnimateSortPath 的 LayerOrder /
    DrawOrder（见 AdobeAnimateDrawItemBuilder.TryAppendSlice），升序 = 从后往前。

    skip_media: 需跳过的 mediaId 集合（如 Ground.png 的纯蓝填充块）。
    drop_layers / only_layers: 按 .res 的 sliceLayerIds（layerDictionary 的 id）
      过滤图层 —— 用于剔除护甲层/水域层，或单独导出某一护甲层。
    """
    offs = props['frameOffsets']; cnts = props['frameCounts']
    if frame_idx >= len(offs):
        return
    start = int(offs[frame_idx]); count = int(cnts[frame_idx])
    mid = props['sliceMediaIds']
    ordr = props['sliceDrawOrders']; tr = props['sliceTransforms']
    al = props['sliceAlpha']; fl = props.get('sliceFlags', None)
    slid = props.get('sliceLayerIds')
    for k in range(count):
        i = start + k
        # 注意：sliceFlags 运行时在渲染路径里根本不读取（只作元数据），
        # 不能拿来当可见性门控，否则会把有效切片错误隐藏 -> 缺块/闪烁。
        lid = 0
        if slid is not None:
            lid = int(slid[i])
            if drop_layers and lid in drop_layers:
                continue
            if only_layers is not None and lid not in only_layers:
                continue
        mediaId = int(mid[i])
        if mediaId < 0 or mediaId >= len(pages):
            continue
        if skip_media is not None and mediaId in skip_media:
            continue
        t = tr[i*6:i*6+6]
        if len(t) < 6:
            continue
        yield mediaId, int(pages[mediaId]), lid, int(ordr[i]), t, \
            float(al[i]) if i < len(al) else 1.0


def slice_bbox(props, frame_idx, rects, pages, skip_media=None, drop_layers=None, only_layers=None):
    """解析法求本帧切片在舞台坐标的包围盒（不栅格化）。

    注意：mediaRects 的 (x,y) 是图集里的源坐标，不是舞台坐标；
    切片的局部几何是以 (0,0) 为左上、尺寸 (w,h) 的矩形，由仿射 t 映射到舞台。
    """
    minx = miny = 1e18; maxx = maxy = -1e18
    for mediaId, page, lid, order, t, alpha in slice_iter(props, frame_idx, pages,
                                                          skip_media, drop_layers, only_layers):
        if mediaId < 0 or mediaId >= len(rects):
            continue
        x, y, w, h = rects[mediaId]
        a, b, c, d, tx, ty = t
        # 局部角点 (0,0)(w,0)(0,h)(w,h) -> 舞台
        for (px, py) in ((0, 0), (w, 0), (0, h), (w, h)):
            sx = a*px + c*py + tx
            sy = b*px + d*py + ty
            minx = min(minx, sx); maxx = max(maxx, sx)
            miny = min(miny, sy); maxy = max(maxy, sy)
    return minx, miny, maxx, maxy


def raster_frame(props, atlas, frame_idx, rects, pages, ox, oy, cw, ch,
                 skip_media=None, drop_layers=None, only_layers=None,
                 media_override=None, stage_transform=None):
    """把一帧栅格化到 (cw×ch) 画布，舞台原点对齐到 (ox,oy)。

    rects[mediaId] = 真图集矩形（来自 manifest）；
    layer = manifest 真图集层。
    overlay: 叠加的「子精灵」——原作里 Sprite 场景挂子节点（如旗子僵尸的
      ZombieFlagpole、雪橇队成员）的情形。所有 Adobe Animate 导出共享同一
      舞台坐标系，所以只要用**宿主**的 (ox,oy,cw,ch) 栅格化子精灵就能天然对位，
      不需要猜挂点。格式见 load_overlay() 的返回值。
    media_override: {mediaId: PIL.Image} —— 换色变体（MediaReplace）用。
      替换图与原图集矩形**同尺寸**（已校验），且局部坐标都从 0,0 起，
      所以直接顶替 crop、把源偏移置 0 即可，仿射矩阵不用改。
    """
    canvas = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
    items = []
    for mediaId, page, lid, order, t, alpha in slice_iter(props, frame_idx, pages,
                                                          skip_media, drop_layers, only_layers):
        if mediaId < 0 or mediaId >= len(rects):
            continue
        fx, fy, fw, fh = [float(v) for v in rects[mediaId]]
        if fw <= 0 or fh <= 0:
            continue
        ov = media_override.get(mediaId) if media_override else None
        if ov is not None:
            crop = ov
            offx = offy = 0.0
        else:
            src = atlas.layer(page)
            aw, ah = src.size
            # 子像素精确：crop 覆盖 float 矩形，分数偏移并入仿射，
            # 这样采样位置与 GPU 按浮点 UV 采样一致（不再 round 到整像素）。
            ix = int(math.floor(fx)); iy = int(math.floor(fy))
            if ix < 0 or iy < 0 or ix >= aw or iy >= ah:
                continue
            iw = int(math.ceil(fx + fw)) - ix
            ih = int(math.ceil(fy + fh)) - iy
            if ix + iw > aw:
                iw = aw - ix
            if iy + ih > ah:
                ih = ah - iy
            if iw <= 0 or ih <= 0:
                continue
            crop = src.crop((ix, iy, ix+iw, iy+ih))
            offx = fx - ix; offy = fy - iy
        a, b, c, d, tx, ty = t
        if stage_transform is not None:
            # Compose the child sprite node's stage transform with the slice.
            # Existing calls omit this and retain their original geometry.
            pa, pb, pc, pd, px, py = stage_transform
            a, b, c, d, tx, ty = (pa*a + pc*b, pb*a + pd*b,
                                   pa*c + pc*d, pb*c + pd*d,
                                   pa*tx + pc*ty + px, pb*tx + pd*ty + py)
        # PIL AFFINE 矩阵：dest(画布) -> 源(crop 像素)
        # 基础逆变换把 dest 映射到 local(0,0)-(w,h)，再平移 (fx-ix, fy-iy) 到 crop 坐标
        dx0 = tx - ox; dy0 = ty - oy
        det = a*d - b*c
        if abs(det) < 1e-9:
            continue
        ia = d/det; ib = -b/det; ic = -c/det; id_ = a/det
        itx = -(ia*dx0 + ic*dy0) + (ia*offx + ic*offy)
        ity = -(ib*dx0 + id_*dy0) + (ib*offx + id_*offy)
        piece = crop.transform((cw, ch), Image.AFFINE,
                               (ia, ic, itx, ib, id_, ity),
                               resample=Image.BILINEAR)
        if alpha < 1.0:
            r, g, b2, aa = piece.split()
            aa = aa.point(lambda v: int(v*alpha))
            piece = Image.merge('RGBA', (r, g, b2, aa))
        # 运行时排序键 = (LayerOrder, DrawOrder)（AdobeAnimateSortPath 去掉
        # ZIndex/TreeOrderPath 后对基础角色就剩这两项）。**必须用 layerId**，
        # 用纹理页号会把同页的切片捆在一起排到最前/最后 —— 橄榄球僵尸的头
        # 就是被第 11 页的三个 upperbody 覆盖掉的。
        items.append((lid, order, piece))
    items.sort(key=lambda z: (z[0], z[1]))
    for _, _, piece in items:
        canvas.alpha_composite(piece)
    return canvas


def make_strip(frames):
    """frames: list[PIL] 等宽等高，横向拼成条。"""
    if not frames:
        return None
    cw, ch = frames[0].size
    strip = Image.new('RGBA', (cw*len(frames), ch), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        strip.paste(f, (i*cw, 0))
    return strip


def find_char_res(pck, name):
    """按角色名找它自己的 Animate .res（排除 Config/Packet/Scene/Armor）。"""
    for x in pck.entries:
        p = x['path']
        if not p.endswith('/%s.res' % name):
            continue
        if '/adobe_animate/' not in p or '/Anime/Character/' not in p:
            continue
        if any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/')):
            continue
        return x
    return None


def overlay_frame_at(overlay, rel_frame, base_fps):
    """子精灵按**时间**（而非帧号）跟随宿主：两侧 fps/帧数常不同
    （旗杆 13 帧、普通僵尸走路 47 帧），按帧号对齐会明显快放。"""
    n = int(overlay.get('frames') or 0)
    if n <= 0:
        return 0
    ofps = float(overlay.get('fps') or base_fps or 12.0)
    t = float(rel_frame) / float(base_fps or 12.0)
    return int(t * ofps + 1e-6) % n


def load_overlay(pck, atlas, manifest_obj, name, clip=None):
    """载入一个「子精灵」用于叠加（旗子僵尸的旗杆、雪橇队成员等）。

    关键前提（已实测）：所有 Adobe Animate 导出共用同一舞台坐标系，
    所以调用方用宿主的 (ox,oy,cw,ch) 栅格化本精灵即可精确对位。
    """
    e = find_char_res(pck, name)
    if e is None:
        print('  [overlay] %s: 找不到 .res' % name)
        return None
    props = parse_res(pck.read(e))
    af = props.get('animeFile')
    resolved = manifest_obj.resolve(af) if (manifest_obj and af) else None
    if resolved is None:
        print('  [overlay] %s: animeFile 不在 manifest' % name)
        return None
    _start, _cnt, rects, pages = resolved
    clips = get_clips(props)
    if not clips:
        print('  [overlay] %s: 无 clips' % name)
        return None
    if clip is None or clip not in clips:
        for want in ('Idle', 'Walk', 'Idle1'):
            if want in clips:
                clip = want
                break
        else:
            clip = sorted(clips)[0]
    f0, f1 = clips[clip]
    follow = None
    if name == 'ZombieFlagpole':
        from pvztool.animation.rebake_plant_giants import scene_nodes
        scene = next(e for e in pck.entries if e['path'].endswith('/ZombieFlag.scn') and '/gameplay/' in e['path'])
        node = next(node for key,node in scene_nodes(pck.read(scene)) if key == name)
        follow = {key:node[key] for key in ('followParentSpriteLayerId','offset','offsetRotate','scale') if key in node}
    return {
        'follow': follow,
        'name': name,
        'clip': clip,
        'props': props,
        'rects': rects,
        'pages': pages,
        'skip': detect_fill_media(atlas, rects, pages),
        'frame0': f0,
        'frames': f1 - f0 + 1,
        'fps': float(props.get('frameRate', 12.0)),
    }


def overlay_stage_transform(overlay, parent, frame):
    """A child follows its parent track even when that track is hidden."""
    node=overlay.get('follow')
    if not node:return None
    from pvztool.animation.follow_layer import follow_pose, child_transform
    pose=follow_pose(parent,frame,int(node['followParentSpriteLayerId']))
    if pose is None:return None
    return child_transform(pose,node.get('scale',[1,1]),node.get('offset',[0,0]),float(node.get('offsetRotate',0)))


def visual_default_hidden_layers(props, variant):
    """Resolve default visual masks using each character's own layer names."""
    raw = props.get('layerDictionary') or {}
    layers = raw.get('__dict__', raw) if isinstance(raw, dict) else {}
    names = {str(k).strip('"'): int(v) for k, v in layers.items()}
    # User preference: hide moustache layers across characters.  Do not use
    # a numeric ID: layer 23, for example, means something else on giants.
    hidden = {lid for name, lid in names.items()
              if name.lower().endswith('_mustache')}
    # 普通僵尸的手分成互斥的两组，原作 TowerDefenseZombieDivineMage.cs 直接叫
    #   LoweredArms = anim_innerarm1/2/3 + Zombie_outerarm_upper(/hand/lower)
    #   RaisedArms  = Zombie_innerarm_screendoor(_hand) + Zombie_outerarm_screendoor
    # 名字里的 "screendoor" 只是最早做这套部件时的用途，并不是铁门专属：
    # 铁门、摇旗、神谕法师共用同一组「抬起来握东西的手」。
    #
    # v138：摇旗以前把 RaisedArms 全关、LoweredArms 全开，结果画面上同时出现
    # 「垂下来的手」和「握旗杆的手」，用户明确指出摇旗左手应该是举起来的。
    # 依据 TowerDefenseZombieFlag.cs：
    #   DamagePointReach("Head")  -> 关 Zombie_flaghand / Zombie_innerarm_screendoor，
    #                               开 anim_innerarm1/2/3（掉头后才切回普通臂）
    #   ArmorDamagePointReach     -> 开 Zombie_innerarm_screendoor，关 anim_innerarm1/2/3
    #   AttackEntered/Exited      -> 仅啃食时临时开 Zombie_outerarm_upper/hand/lower
    # 摇旗左臂保留 flaghand + innerarm_screendoor；右臂保留普通垂下的
    # outerarm_upper/lower/hand，隐藏两只铁门手（25/26）。两套不能同时画。
    hands = {
        'ZombieNormal': ('Zombie_flaghand', 'Zombie_innerarm_screendoor',
                         'Zombie_innerarm_screendoor_hand', 'Zombie_outerarm_screendoor'),
        'ZombieFlag': ('anim_innerarm1', 'anim_innerarm2', 'anim_innerarm3',
                       'Zombie_innerarm_screendoor_hand', 'Zombie_outerarm_screendoor'),
        'ZombieNormalScreendoor': ('anim_innerarm1', 'anim_innerarm2', 'anim_innerarm3',
                                   'Zombie_flaghand', 'Zombie_outerarm_hand',
                                   'Zombie_outerarm_upper', 'Zombie_outerarm_lower'),
        # v140：摇旗 + 铁门是「预留组合变体」。原作没有正式类型，但用户明确
        # 要求「没有归没有，渲染还是不要出问题，也许之后我会想加上呢」。
        # 实测层 5(Zombie_innerarm_screendoor) + 25(..._hand) 是拿铁门的
        # 左臂（棕色袖子 + 小绿手，位于门板左上），26(Zombie_outerarm_
        # screendoor) 是拿门的右手。摇旗时左手已经在握旗杆（层 4），所以
        # 组合态必须把 5/25/26 全部从 body 拿掉，只把 26 作为前景手在门
        # 之后画回来；否则要么多一只手、要么残留一截棕色断臂。
        # 26 也写进 hidden 是为了表达「body 里不该有它」，前景条带由
        # export_character() 的 FRONT_LAYER_RULES 单独 only_layers 烘出。
        'ZombieFlagScreendoor': ('anim_innerarm1', 'anim_innerarm2', 'anim_innerarm3',
                                 'Zombie_outerarm_hand', 'Zombie_outerarm_upper',
                                 'Zombie_outerarm_lower',
                                 'Zombie_innerarm_screendoor',
                                 'Zombie_innerarm_screendoor_hand',
                                 'Zombie_outerarm_screendoor'),
    }
    if variant in hands:
        missing = set(hands[variant]) - names.keys()
        if missing:
            raise ValueError(f'{variant}: missing expected layers {sorted(missing)}')
        hidden.update(names[name] for name in hands[variant])

    # v151：同时具备「举起」和「垂下」两套手臂的角色，是手里举着东西的
    # （传送门 ZombiePortal、盾牌 ZombieShieldArmor、神谕法师 ZombieDivineMage）。
    # 原作靠代码在 RaisedArms / LoweredArms 之间切换，离线烘焙只能选一套；
    # 两套都留着就一次画四条胳膊 —— 用户报的「有多手渲染」就是这个。
    # 判据用图层名而不是角色名：全库只有 4 个角色同时具备两套（其余要么只有垂下
    # 那套），ZombieNormal 走上面的显式规则（它是垂下那套）。
    LOWERED_ARMS = ('anim_innerarm1', 'anim_innerarm2', 'anim_innerarm3',
                    'Zombie_outerarm_hand', 'Zombie_outerarm_upper',
                    'Zombie_outerarm_lower')
    if variant not in hands and 'Zombie_innerarm_screendoor' in names:
        hidden.update(names[n] for n in LOWERED_ARMS if n in names)
    return hidden


def visual_default_hidden_media(props):
    """Hide named moustache media even when their layer has a generic name.

    For example ZombieHypnotist uses 图层_6 for its moustache, so filtering
    only layer names misses it and may hide unrelated media on that layer.
    """
    raw = props.get('mediaDictionary') or {}
    media = raw.get('__dict__', raw) if isinstance(raw, dict) else {}
    return {int(value) for name, value in media.items()
            if 'mustache' in str(name).strip('"').lower()}


# v145：Adobe Animate 的「地面参考层」在导出成 Godot 图集时会被塞进一张
# 120x120 的占位贴图，名字固定叫 Ground.png。它在原作里是 never-visible 的
# 参考层（对应 layerDictionary 的 _ground），离线栅格化一旦采样就会在僵尸
# 脚下/身后留下一块不透明的彩色方块 —— 用户反馈的「渲染了不该渲染的、
# 类似地面的东西」就是它。
#
# 旧链路只靠 detect_fill_media() 的「近纯色 + 蓝色 (90,110,225)」判据识别，
# 而占位贴图在不同章节被打包成不同花纹：
#   - 96 个角色：纯蓝 #5A6EE1（旧判据能拦住）；
#   - ZombieBobsledMember / ZombieBobsledMemberRedHelmet：
#     120x120 彩色竖条，mean≈(213,209,211) std≈61（旧判据漏）；
#   - ZombieNecromancer / ZombieSkeleton：
#     120x120 品红竖条，mean≈(248,135,221) std≈72（旧判据漏）。
# 花纹是打包器生成的，随时可能换，按颜色去追永远追不完；按媒体名过滤才稳。
# 注意只认精确的 Ground.png —— Zombie_digger_rise_ground.png 是矿工钻地时
# 真实要画的土堆，g2122.jpg 之类是空占位但本来 alpha=0，都不能误杀。
GROUND_REFERENCE_MEDIA = frozenset(('ground.png',))


def ground_reference_media_ids(props):
    """返回 Ground.png 这类地面参考层 mediaId 集合（按名字，不按颜色）。"""
    raw = props.get('mediaDictionary') or {}
    media = raw.get('__dict__', raw) if isinstance(raw, dict) else {}
    return {int(value) for name, value in media.items()
            if str(name).strip('"').lower() in GROUND_REFERENCE_MEDIA}


def export_character(pck, atlas, manifest_obj, res_entry, outdir, trim=False,
                     drop_layers=None, export_armor=True, export_nohead=True,
                     export_noarm=True, media_replace=None, overlay=None):
    raw = pck.read(res_entry)
    props = parse_res(raw)
    if props.get('frameMax', 0) == 0:
        return None
    clips = get_clips(props)
    if not clips:
        return None
    anime_file = props.get('animeFile')
    resolved = manifest_obj.resolve(anime_file) if (manifest_obj and anime_file) else None
    if resolved is None:
        print('  [warn] %s: animeFile not in manifest (%r)'
              % (os.path.basename(res_entry['path']), anime_file))
        return None
    start, count, rects, pages = resolved
    frame_max = int(props['frameMax'])
    fps = float(props.get('frameRate', 12.0))

    # 跳过地面参考层 / 打包器占位块，避免僵尸脚下出现彩色方块。
    # v145：颜色判据只能抓住纯蓝版，彩色竖条 / 品红竖条版的 Ground.png
    # 必须按媒体名兜底（详见 ground_reference_media_ids 的注释）。
    skip_media = detect_fill_media(atlas, rects, pages)
    named_ground = ground_reference_media_ids(props)
    if named_ground - skip_media:
        print('  [skip-ground] %s: Ground.png style media -> %s'
              % (os.path.basename(res_entry['path']),
                 sorted(named_ground - skip_media)))
    skip_media |= named_ground
    if skip_media:
        print('  [skip-fill] %s: %d fill media -> %s'
              % (os.path.basename(res_entry['path']), len(skip_media), sorted(skip_media)))

    # 换色变体（MediaReplace）：媒体名 -> 替换图。替换图与图集矩形同尺寸，
    # 直接顶替 raster_frame 的取图源，几何不变。
    media_override = None
    if media_replace:
        md = props.get('mediaDictionary')
        md = md.get('__dict__', md) if isinstance(md, dict) else md
        media_override = {}
        for k, v in (md or {}).items():
            nm = str(k).strip('"')
            if nm in media_replace:
                media_override[int(v)] = media_replace[nm]
        if media_override:
            print('  [media-replace] %s: %d medias -> %s'
                  % (os.path.basename(res_entry['path']), len(media_override),
                     sorted(media_replace.keys())))

    # Retain the source bounding box, but make moustache media transparent.
    # Some source assets share a generically named layer with other art.
    hidden_media = (visual_default_hidden_media(props)
                    if '/Zombie/' in res_entry['path'] else set())
    if hidden_media:
        media_override = dict(media_override or {})
        for media_id in hidden_media:
            media_override[media_id] = Image.new('RGBA', (1, 1))

    # 陆地默认关闭的图层（护甲预置层 + 水域层），由调用方覆盖或按 layerDictionary 自动算。
    variant = os.path.basename(res_entry['path']).rsplit('.', 1)[0]
    # v140：摇旗系变体（含预留的摇旗铁门）共用同一套「破损旗 / 掉头切臂 /
    # 旗帜作为背景子精灵」逻辑，不能只按字面量 'ZombieFlag' 判断。
    is_flag_variant = variant in ('ZombieFlag', 'ZombieFlagScreendoor')
    auto_drop, armor_map = layer_masks(props, variant)
    drop = set(auto_drop) if drop_layers is None else set(drop_layers)
    visual_hidden = (visual_default_hidden_layers(props, variant)
                     if '/Zombie/' in res_entry['path'] else set())
    drop.update(visual_hidden)
    # Shield hands must be emitted separately and drawn after the door armor.
    # Keeping them in the body would let the door obscure the foreground hand.
    #
    # v138：原来只有 ZombieNormalScreendoor 会拆前景手，其它铁门变体共用
    # ZombieNormal 身体时门板会把「拿门的手」盖住，改为按护甲名判定并在
    # 运行时把 __shield_front 画在门之后。
    #
    # v139 曾用「摇旗铁门干脆不产前景条带」来消掉多余的手。v140 按用户
    # 要求改成正式的组合规则：原作没有这个类型，但渲染规则必须完整，随时可加。
    #   ZombieNormalScreendoor : 两只拿门的手 25 + 26 都在门后补画；
    #   ZombieFlagScreendoor   : 只补 26（右手）；5/25 左臂不绘制。
    # 两张前景条带都从 body 的 drop 里抽走，运行时在门之后按同一 resident
    # 帧叠回，保证「门 -> 手」的编号层序。
    FRONT_LAYER_RULES = {
        'ZombieNormalScreendoor': ('Zombie_innerarm_screendoor_hand',
                                   'Zombie_outerarm_screendoor'),
        'ZombieFlagScreendoor': ('Zombie_outerarm_screendoor',),
    }
    front_layers = set()
    if variant in FRONT_LAYER_RULES:
        raw_layers = props.get('layerDictionary') or {}
        raw_layers = raw_layers.get('__dict__', raw_layers)
        layer_names = {str(k).strip('"'): int(v) for k, v in raw_layers.items()}
        front_layers = {layer_names[n] for n in FRONT_LAYER_RULES[variant]}
        drop.update(front_layers)
    if drop:
        print('  [skip-layer] %s: %d layers -> %s'
              % (os.path.basename(res_entry['path']), len(drop), sorted(drop)))

    # 头部图层集合：植物变体（ZombieNormalPeaShooter 等）要拿「无头身体」再套植物头，
    # 否则僵尸的脸会和植物头一起露出来。
    ld = props.get('layerDictionary')
    ld = ld.get('__dict__', ld) if isinstance(ld, dict) else ld
    head_layers = set()
    arm_layers = set()
    if ld:
        _cn = os.path.basename(res_entry['path']).rsplit('.', 1)[0]
        for k in ld:
            if is_head_layer(k, _cn):
                head_layers.add(int(ld[k]))
            elif is_arm_layer(k):
                arm_layers.add(int(ld[k]))
        if head_layers:
            print('  [head-layer] %s: %d layers -> %s'
                  % (_cn, len(head_layers), sorted(head_layers)))
        if arm_layers:
            print('  [arm-layer] %s: %d layers -> %s'
                  % (_cn, len(arm_layers), sorted(arm_layers)))

    # 逐帧事件（gameplay 触发器，如 'fire' = 抛射起点）
    raw_events = props.get('events')
    events = []
    if isinstance(raw_events, (list, tuple)):
        for fi, lst in enumerate(raw_events):
            if not lst:
                continue
            for item in lst:
                d = item['__dict__'] if isinstance(item, dict) and '__dict__' in item else item
                if not isinstance(d, dict):
                    continue
                cmd = d.get('"Command"', d.get('Command'))
                arg = d.get('"Argument"', d.get('Argument'))
                events.append({'frame': fi, 'command': cmd, 'argument': arg})

    # 1) 解析法求全角色统一包围盒（所有帧）。
    #    水域层（白水花/泳圈）要排除：它们会把画布往下撑出去，脚底就不在
    #    画布底边了。护甲层（路障/铁桶/铁门）**必须保留**：护甲条和 body 条
    #    共用同一个 cell，把锥桶的尖顶切掉就等于把路障削平。
    arm_ids = set(armor_map.values()) if armor_map else set()
    # Keep shared-body variants aligned with the original PNG cell geometry.
    # Visibility masks must not shrink the canvas used for positions/armor.
    # 只有真正从 body 抽走的层才该从包围盒里排除；visibility mask 与
    # front_layers 里没被 drop 的层仍留在 body 里，排除它们会把画布算小。
    bbox_drop = (drop - visual_hidden - (front_layers & drop)) - arm_ids
    minx = miny = 1e18; maxx = maxy = -1e18
    for f in range(frame_max):
        b = slice_bbox(props, f, rects, pages, skip_media, drop_layers=bbox_drop)
        if b[0] >= 1e17:
            continue
        minx = min(minx, b[0]); maxx = max(maxx, b[2])
        miny = min(miny, b[1]); maxy = max(maxy, b[3])
    if minx >= 1e17:
        return None
    # 留 1px 边
    ox = math.floor(minx); oy = math.floor(miny)
    cw = max(1, int(math.ceil(maxx) - ox))
    ch = max(1, int(math.ceil(maxy) - oy))

    # 1b) 「站立姿态」包围盒 —— 走路/待机/跑动这几类 clip 的并集。
    # 死亡/游泳/跳舞会把身体挪到别处，只能用常态 clip 才有意义。
    # 烘焙脚本按它把每种僵尸归一化到同一像素高度、并把脚底钉在 cell 的
    # 同一条基线上（否则大死亡动画的僵尸会被画得又小又飘）。
    stand = None
    stand_clips = [c for c in clips
                   if any(k in c.lower() for k in ('walk', 'idle', 'run', 'drive'))
                   and 'death' not in c.lower() and 'die' not in c.lower()]
    if stand_clips:
        sx0 = sy0 = 1e18; sx1 = sy1 = -1e18
        for c in stand_clips:
            f0, f1 = clips[c]
            for f in range(f0, f1 + 1):
                b = slice_bbox(props, f, rects, pages, skip_media, drop_layers=bbox_drop)
                if b[0] >= 1e17:
                    continue
                sx0 = min(sx0, b[0]); sx1 = max(sx1, b[2])
                sy0 = min(sy0, b[1]); sy1 = max(sy1, b[3])
        if sx0 < 1e17:
            stand = [round(sx0 - ox, 2), round(sy0 - oy, 2),
                     round(sx1 - ox, 2), round(sy1 - oy, 2)]

    name = os.path.basename(res_entry['path']).rsplit('.', 1)[0]
    cdir = os.path.join(outdir, name)
    os.makedirs(cdir, exist_ok=True)

    used_layers = set()
    for f in range(frame_max):
        for mediaId, page, lid, order, t, alpha in slice_iter(props, f, pages, skip_media):
            used_layers.add(page)

    # 按 clip 名首词分组（CamelCase 首词），用于提示原生引擎哪些 clip 是分层叠加的
    # （如 Body / Head），哪些是整身互斥状态（Idle/Fire）或变体（Idle1/Idle2）。
    def split_prefix(name):
        m = re.match(r'^([A-Z][a-z]+)', name)
        return m.group(1) if m else name
    groups = {}
    for c in clips:
        groups.setdefault(split_prefix(c), []).append(c)

    manifest = {
        'name': name,
        'path': res_entry['path'],
        'type': 'plant' if '/Plant/' in res_entry['path'] else ('zombie' if '/Zombie/' in res_entry['path'] else 'other'),
        'anime_file': anime_file,
        'fps': fps,
        'frame_max': frame_max,
        'cell_w': cw,
        'cell_h': ch,
        'pivot': [round(cw/2.0, 2), float(ch)],   # 脚底居中（画布局部坐标）
        'stand': stand,                          # 站立姿态局部包围盒 [x0,y0,x1,y1]
        'atlas_layers_used': sorted(used_layers),
        'clip_groups': groups,
        'events': events,
        'clips': {},
        'visual_hidden_layers': sorted(visual_hidden),
        'visual_hidden_media': sorted(hidden_media),
        'foreground_layers': sorted(front_layers),
    }

    # ---- DamagePoint 配置（v62）：原作的「掉胳膊 / 掉头」机制 ----
    # 优先级：配置里的图层名 > 按命名规则猜的 head_layers/arm_layers。
    # 配置还带来断口贴图（replaceMedia），这是"掉胳膊"看起来像掉胳膊的关键：
    # 只关手臂会在肩膀留空洞，原作是把上臂换成「袖子 + 白骨截面」的图。
    damage_name = 'ZombieNormal' if name in ('ZombieNormalScreendoor', 'ZombieFlag',
                                             'ZombieFlagScreendoor') else name
    dp = damage_point_cfgs(pck, damage_name) if '/Zombie/' in res_entry['path'] else {}
    dp_head = dp.get('Head') or {}
    dp_arm = dp.get('Arm') or {}
    angry_head = None
    if name == 'ZombiePaper':
        raw_media = props.get('mediaDictionary') or {}
        raw_media = raw_media.get('__dict__', raw_media)
        media_names = {str(k).strip('"'): int(v) for k, v in raw_media.items()}
        head_id = media_names.get('Zombie_head.png')
        if head_id is None:
            raise ValueError('ZombiePaper: source head media not found')
        texture = ('res://Asset/AtlasSource/DamagePoint/Anime/Character/Zombie/'
                   'Chapter1/Paper/DamagePoint/Zombie_paper_madhead.png')
        image = media_image(pck, texture)
        if image is None:
            raise ValueError(f'ZombiePaper: angry head texture missing: {texture}')
        angry_head = (head_id, image)
    armor_stage_media = {}
    if name in ('ZombieNormal', 'ZombieFlag'):
        raw_media = props.get('mediaDictionary') or {}
        raw_media = raw_media.get('__dict__', raw_media)
        media_names = {str(k).strip('"'): int(v) for k, v in raw_media.items()}
        for kind in ('Cone', 'Bucket'):
            media_id = media_names.get(f'Zombie_{kind.lower()}1.png')
            if media_id is None:
                continue
            for stage in (0, 1, 2):
                texture = (f'res://Asset/AtlasSource/Armor/Texture/Character/Armor/'
                           f'{kind}/Zombie{kind}{stage+1}.png')
                image = media_image(pck, texture)
                if image is None:
                    raise ValueError(f'Missing armor texture: {texture}')
                armor_stage_media[(kind.lower(), stage)] = (media_id, image)
    _ld_names = {}
    if ld:
        _ld_names = {k.strip('"'): int(v) for k, v in ld.items()}
    head_close = {_ld_names[n] for n in dp_head.get('close', []) if n in _ld_names}
    # 配置漏了胡子：Zombie_mustache 在本作里被拆成独立图层，掉头后会在
    # 脖子下方留一撮悬空的黑毛（头部精灵本身是带胡子的）。补上。
    for _n, _i in _ld_names.items():
        if _n.lower().endswith('_mustache'):
            head_close.add(_i)
    arm_close = {_ld_names[n] for n in dp_arm.get('close', []) if n in _ld_names}
    arm_override = {}
    if dp_arm.get('media_name') and dp_arm.get('media_path'):
        _aimg = media_image(pck, dp_arm['media_path'])
        _md = props.get('mediaDictionary')
        _md = _md.get('__dict__', _md) if isinstance(_md, dict) else _md
        if _aimg is not None and _md:
            for _k, _v in _md.items():
                if str(_k).strip('"') == dp_arm['media_name']:
                    arm_override[int(_v)] = _aimg
    if dp_arm or dp_head:
        print('  [damage-point] %s: arm_close=%s arm_media=%s head_close=%s'
              % (name, sorted(arm_close), bool(arm_override), sorted(head_close)))
    manifest['damage_points'] = {
        'arm_close': sorted(arm_close), 'head_close': sorted(head_close),
        'arm_media': dp_arm.get('media_name'),
        'arm_img': bool(arm_override),
        'head_percentage': dp_head.get('percentage'),
    }

    # 头部锚点：把头图层并集包围盒换算到 cell 局部坐标，供「植物头」变体在
    # 烘焙期合成时对位。原作 Head 是固定的子节点（ZombieNormalPeaShooterSprite.head，
    # BatchPhysicsUpdate 只同步播放状态、不跟随身体头部抖动），所以取所有帧的
    # 并集当静态锚点，与实机行为一致。
    head_bbox = None
    if head_layers:
        # 只在「常态」clip 上统计：Digger 的 Dig/Rise、Snorkle 的 Swim、
        # 各僵尸的 Dance 等特技 clip 会把身体挪到别处，并集会把头框撑成整个画布。
        # 注意 'Death' 里含 'eat'，必须先排除死亡类，否则死亡动画会把头框撑大。
        calm = [c for c in clips
                if any(k in c.lower() for k in ('walk', 'idle', 'eat', 'run'))
                and 'death' not in c.lower() and 'die' not in c.lower()]
        if not calm:
            calm = list(clips)[:1]
        calm_frames = set()
        for c in calm:
            f0, f1 = clips[c]
            calm_frames.update(range(f0, f1 + 1))
        hx0 = hy0 = 1e18; hx1 = hy1 = -1e18
        for f in sorted(calm_frames):
            b = slice_bbox(props, f, rects, pages, skip_media, only_layers=head_layers)
            if b[0] >= 1e17:
                continue
            hx0 = min(hx0, b[0]); hx1 = max(hx1, b[2])
            hy0 = min(hy0, b[1]); hy1 = max(hy1, b[3])
        if hx0 < 1e17:
            head_bbox = [round(hx0 - ox, 1), round(hy0 - oy, 1),
                         round(hx1 - ox, 1), round(hy1 - oy, 1)]
            manifest['head_bbox'] = head_bbox
            manifest['head_bbox_clips'] = calm

    # Render detached layers directly: subtracting final alpha loses pixels
    # wherever the body behind a limb is also opaque. Keep source transforms,
    # ordering and variant media; never apply the damaged-body stump override.
    _calm = [c for c in clips if any(k in c.lower() for k in ('walk', 'idle'))] \
            or list(clips)[:1]
    if _calm:
        _f = clips[_calm[0]][0]
        for _suf, _selected, _key in (
                ('head', head_close or head_layers, 'head_png'),
                ('arm', arm_close or arm_layers, 'arm_png')):
            _r = render_detached_piece(
                props, atlas, _f, rects, pages, ox, oy, cw, ch,
                _selected, skip_media=skip_media, drop_layers=drop,
                media_override=media_override)
            if not _r:
                continue
            _piece, _bb = _r
            _pp = os.path.join(cdir, "%s__%s.png" % (name, _suf))
            _piece.save(_pp)
            manifest[_key] = {
                'png': os.path.relpath(_pp, outdir),
                'bbox': [int(v) for v in _bb],
                'extraction': 'source_layers',
                'layers': sorted(_selected),
                'source_frame': _f,
            }
            print('  [piece] %s: %s %dx%d @%d,%d'
                  % (name, _suf, _piece.size[0], _piece.size[1], _bb[0], _bb[1]))

    flag_damage_media = None
    if is_flag_variant and overlay:
        # TowerDefenseZombieFlag.DamagePointReach("Arm") replaces the flag
        # with ZombieFllag2.png; its Head event hides the entire flag child.
        flag_tex = media_image(pck, 'res://Asset/Anime/Character/Zombie/Chapter1/Normal/Flagpole/ZombieFllag2.png')
        ovs = overlay if isinstance(overlay, list) else [overlay]
        for ov in ovs:
            if ov.get('name') != 'ZombieFlagpole':
                continue
            raw_media = ov['props'].get('mediaDictionary') or {}
            raw_media = raw_media.get('__dict__', raw_media)
            ids = {str(k).strip('"'): int(v) for k, v in raw_media.items()}
            mid = ids.get('Zombie_flag1.png')
            if mid is None or flag_tex is None:
                raise ValueError('%s: missing flag damage media' % name)
            rect = ov['rects'][mid]
            if flag_tex.size != (int(rect[2]), int(rect[3])):
                raise ValueError('%s: damaged flag dimensions differ' % name)
            flag_damage_media = {mid: flag_tex}

    for clip, (f0, f1) in clips.items():
        clip_media_override = media_override
        if angry_head and clip in ('AngryWalk', 'AngryEat'):
            clip_media_override = dict(media_override or {})
            clip_media_override[angry_head[0]] = angry_head[1]
        clip_drop = set(drop)
        is_death = 'death' in clip.lower() or clip.lower() == 'die'
        if name in ('ZombieBobsledMember','ZombieBobsledMemberRedHelmet'):
            raw=props.get('layerDictionary',{});raw=raw.get('__dict__',raw)
            layer_names={str(k).strip('"'):int(v) for k,v in raw.items()}
            inactive=('Zombie_outerarm_hand','Zombie_outerarm_lower') if clip=='Eat' else ('Zombie_outerarm_handeating','Zombie_outerarm_lowereating')
            clip_drop.update(layer_names[n] for n in inactive if n in layer_names)
        if is_flag_variant and is_death:
            # The original Head damage event puts back the normal inner arm,
            # removes the flag hand and hides the flagpole child.
            raw_layers = props.get('layerDictionary') or {}
            raw_layers = raw_layers.get('__dict__', raw_layers)
            names = {str(k).strip('"'): int(v) for k, v in raw_layers.items()}
            clip_drop.difference_update(names[n] for n in ('anim_innerarm1','anim_innerarm2','anim_innerarm3') if n in names)
            clip_drop.update(names[n] for n in ('Zombie_flaghand','Zombie_innerarm_screendoor') if n in names)
        if name == 'ZombieDigger' and clip != 'Dig':
            # Both natural emergence and magnet extraction remove Pick before
            # Drill/Land/Walk/Eat; the underground Dig clip retains it.
            raw_layers = props.get('layerDictionary') or {}
            raw_layers = raw_layers.get('__dict__', raw_layers)
            names = {str(k).strip('"'): int(v) for k, v in raw_layers.items()}
            if 'Zombie_digger_pickaxe' not in names:
                raise ValueError('ZombieDigger: pickaxe layer not found')
            clip_drop.add(names['Zombie_digger_pickaxe'])
        frames = []
        for f in range(f0, f1+1):
            img = raster_frame(props, atlas, f, rects, pages, ox, oy, cw, ch,
                               skip_media, drop_layers=clip_drop,
                               media_override=clip_media_override)
            if img is None:
                continue
            for ov in (overlay if isinstance(overlay, list) else ([overlay] if overlay else [])):
                if is_flag_variant and is_death and ov.get('name') == 'ZombieFlagpole':
                    continue
                of = overlay_frame_at(ov, f - f0, fps)
                oimg = raster_frame(ov['props'], atlas, ov['frame0'] + of,
                                    ov['rects'], ov['pages'], ox, oy, cw, ch,
                                    ov['skip'], stage_transform=overlay_stage_transform(ov,props,f))
                if oimg is None:
                    continue
                dx, dy = int(round(ov.get('dx', 0))), int(round(ov.get('dy', 0)))
                if dx or dy:
                    shifted = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
                    shifted.paste(oimg, (dx, dy), oimg)
                    oimg = shifted
                # v139：ZombieFlagpole 是挂在身体后面的子精灵，旗面/旗杆的
                # 层次低于脑袋与护具（路障、铁桶）。以前把 overlay 叠在 body
                # 之后，旗子会压在头上、也会压在随后叠上来的护甲之前。
                # 改成「先旗帜、后身体」：头在 body 里，护甲是运行时叠在
                # body 之后的独立条带，两者自然都盖住旗帜；握旗杆的手
                # （层 4 Zombie_flaghand）也在 body 里，仍压在旗杆上。
                merged = oimg.copy()
                merged.alpha_composite(img)
                img = merged
            if trim:
                img = trim_img(img)
            frames.append(img)
        if not frames:
            continue
        strip = make_strip(frames)
        spath = os.path.join(cdir, "%s_%s.png" % (name, clip))
        strip.save(spath)
        clip_events = [{'rel': e['frame'] - f0, 'command': e['command'], 'argument': e['argument']}
                       for e in events if f0 <= e['frame'] <= f1]
        manifest['clips'][clip] = {
            'strip': os.path.relpath(spath, outdir),
            'frames': len(frames),
            'fps': fps,
            'loop': clip.lower().find('idle') >= 0 or clip.lower().find('walk') >= 0,
            'frame0': f0,
            'frame1': f1,
            'events': clip_events,
        }

        if front_layers:
            # Keep source frame geometry identical to the body and armor.
            front_frames = [raster_frame(props, atlas, f, rects, pages, ox, oy,
                                         cw, ch, skip_media, only_layers=front_layers,
                                         media_override=media_override)
                            for f in range(f0, f1 + 1)]
            if len(front_frames) != len(frames) or any(im is None for im in front_frames):
                raise ValueError(f'{name}/{clip}: incomplete foreground frames')
            front_path = os.path.join(cdir, f'{name}_{clip}__foreground.png')
            make_strip(front_frames).save(front_path)
            manifest.setdefault('foreground_strips', {})[clip] = {
                'strip': os.path.relpath(front_path, outdir), 'frames': len(front_frames)}
            # DamagePoint Arm removes the affected hand layer while preserving
            # any shield hand that remains attached.
            if ('walk' in clip.lower() or 'eat' in clip.lower() or 'death' in clip.lower()):
                remaining = front_layers - arm_close
                damaged = [raster_frame(props, atlas, f, rects, pages, ox, oy,
                                        cw, ch, skip_media, only_layers=remaining,
                                        media_override=media_override)
                           if remaining else Image.new('RGBA', (cw, ch))
                           for f in range(f0, f1 + 1)]
                if any(im is None for im in damaged):
                    raise ValueError(f'{name}/{clip}: incomplete damaged foreground frames')
                front_path = os.path.join(cdir, f'{name}_{clip}__foreground_noarm.png')
                make_strip(damaged).save(front_path)
                manifest.setdefault('foreground_noarm_strips', {})[clip] = {
                    'strip': os.path.relpath(front_path, outdir), 'frames': len(damaged)}

        # 护甲条：只画某一护甲预置层，cell/帧数与 body 条完全一致，
        # C 侧按同帧号叠加即可精确对位（图层自带 transform，不需要猜挂点）。
        if export_armor and armor_map:
            for aname, alid in armor_map.items():
                aframes = []
                for f in range(f0, f1+1):
                    aimg = raster_frame(props, atlas, f, rects, pages, ox, oy, cw, ch,
                                        skip_media, only_layers={alid},
                                        media_override=media_override)
                    if aimg is None:
                        continue
                    if trim:
                        aimg = trim_img(aimg)
                    aframes.append(aimg)
                if not aframes:
                    continue
                # 全透明说明这个 clip 里没有该护甲层，跳过省体积
                if not any(im.getbbox() for im in aframes):
                    continue
                astrip = make_strip(aframes)
                apath = os.path.join(cdir, "%s_%s__armor_%s.png" % (name, clip, aname.replace('anim_', '')))
                astrip.save(apath)
                manifest.setdefault('armor_strips', {}).setdefault(aname.replace('anim_', ''), {})[clip] = {
                    'strip': os.path.relpath(apath, outdir),
                    'frames': len(aframes),
                }
                kind = aname.replace('anim_', '')
                for stage in (0, 1, 2):
                    stage_media = armor_stage_media.get((kind, stage))
                    if not stage_media:
                        continue
                    media_id, replacement = stage_media
                    overrides = dict(media_override or {})
                    overrides[media_id] = replacement
                    staged = [raster_frame(props, atlas, f, rects, pages, ox, oy,
                                           cw, ch, skip_media, only_layers={alid},
                                           media_override=overrides)
                              for f in range(f0, f1 + 1)]
                    if any(im is None for im in staged):
                        raise ValueError(f'{name}/{clip}: incomplete {kind} stage {stage}')
                    stage_path = os.path.join(cdir, f'{name}_{clip}__armor_{kind}_stage{stage}.png')
                    make_strip(staged).save(stage_path)
                    manifest.setdefault('armor_stage_strips', {}).setdefault(kind, {}).setdefault(stage, {})[clip] = {
                        'strip': os.path.relpath(stage_path, outdir), 'frames': len(staged)}

        # 无头身体条：drop=自动关层 + 头部层。植物变体（ZombieNormalPeaShooter 等）
        # 用这条当身体，再把植物头贴到 head_bbox 上，才不会有僵尸脸露出来。
        # 衍生「缺部件」身体条（v62）：把指定图层关掉重新合成。
        # 三条条 cell/帧数与 body 条完全一致，运行时可按同帧号替换绘制：
        #   __nohead  关头部  -> 植物头变体的身体 / 头被打掉之后的身体
        #   __noarm   关外臂  -> 胳膊被打掉之后的身体
        #   __nhna    关头部+外臂 -> 头也被打掉之后倒地（尸体无头无臂）
        def _strip_variant(suffix, dropped, extra_override=None):
            vframes = []
            mask = clip_drop | dropped
            mo = clip_media_override
            if extra_override:
                mo = dict(clip_media_override or {})
                mo.update(extra_override)
            for f in range(f0, f1 + 1):
                vimg = raster_frame(props, atlas, f, rects, pages, ox, oy, cw, ch,
                                    skip_media, drop_layers=mask,
                                    media_override=mo)
                if vimg is None:
                    continue
                if is_flag_variant and suffix == 'noarm' and not is_death:
                    for ov in (overlay if isinstance(overlay, list) else ([overlay] if overlay else [])):
                        if ov.get('name') != 'ZombieFlagpole':
                            continue
                        if flag_damage_media is None:
                            raise ValueError('%s: missing damaged flag overlay' % name)
                        of = overlay_frame_at(ov, f - f0, fps)
                        oimg = raster_frame(ov['props'], atlas, ov['frame0'] + of,
                                            ov['rects'], ov['pages'], ox, oy, cw, ch,
                                            ov['skip'], media_override=flag_damage_media,
                                            stage_transform=overlay_stage_transform(ov,props,f))
                        # v139：与主条带一致，破损旗也是背景层（见上）。
                        merged = oimg.copy()
                        merged.alpha_composite(vimg)
                        vimg = merged
                if trim:
                    vimg = trim_img(vimg)
                vframes.append(vimg)
            if not vframes:
                return
            vstrip = make_strip(vframes)
            vpath = os.path.join(cdir, "%s_%s__%s.png" % (name, clip, suffix))
            vstrip.save(vpath)
            key = {'nohead': 'nohead_strips', 'noarm': 'noarm_strips',
                   'nhna': 'nharm_strips'}[suffix]
            manifest.setdefault(key, {})[clip] = {
                'strip': os.path.relpath(vpath, outdir),
                'frames': len(vframes),
            }

        # 缺口部件身体条（v62）：按 DamagePoint 配置关图层 + 换断口贴图。
        #   __nohead  关头部层        -> 掉头之后的身体（也是植物头变体的身体）
        #   __noarm   关小臂手 + 上臂换断口图 -> 掉胳膊之后的身体
        #
        # v147：DamagePoint 的 head_close 只关 anim_head1/2/hair（原作里头盔是
        # 独立护甲件，掉头时留着），但植物头变体要用 __nohead 当身体 ——
        # 头盔若留在身体上，植物头就会画在头盔前面/被头盔顶穿（用户反馈的
        # 「植物头早于头部护甲」）。所以这里取并集，把 head_layers 里识别到的
        # 帽子类图层（_helmet/_hardhat/_cap/_beanie 等）一起关掉。
        # 对普通僵尸没有副作用：ZombieNormal 的 head_close 与 head_layers 相同。
        _drop_head = set(head_close or ()) | set(head_layers or ())
        _drop_arm = arm_close or arm_layers
        if export_nohead and _drop_head:
            _strip_variant('nohead', _drop_head)
        _lc = clip.lower()
        _death = ('death' in _lc or _lc == 'die')
        _moving = (not _death) and any(k in _lc for k in ('walk', 'idle', 'eat', 'run', 'drive'))
        # 死亡条也要无臂版：胳膊在 50% 血就掉了，尸体不能又长出手臂。
        # （头不用管：本作 Death 动画本身就是无头的，逐层核实过 head 层全空。）
        if export_noarm and _drop_arm and (_moving or _death):
            _strip_variant('noarm', _drop_arm, arm_override or None)
    if not manifest['clips']:
        return None
    mpath = os.path.join(cdir, 'manifest.json')
    json.dump(manifest, open(mpath, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    return manifest


def trim_img(img, thr=8):
    a = img.getchannel('A')
    bbox = a.point(lambda v: 255 if v > thr else 0).getbbox()
    return img.crop(bbox) if bbox else img


def list_chars(pck, limit=0):
    out = []
    for e in pck.entries:
        p = e['path']
        if '.godot/exported/adobe_animate/Asset/Anime/Character/' in p and p.endswith('.res'):
            # Character animations can be nested under chapter and subcharacter directories.
            if '/Config/' in p or '/Packet/' in p or '/Scene/' in p:
                continue
            base = os.path.basename(p)[:-4]
            typ = 'plant' if '/Plant/' in p else ('zombie' if '/Zombie/' in p else 'other')
            out.append((base, typ, p))
    if limit:
        out = out[:limit]
    return out


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd')
    for c in ('list-chars', 'char', 'run'):
        sc = sub.add_parser(c)
        sc.add_argument('--pck', default=DEFAULT_PCK)
        sc.add_argument('--atlas', default=DEFAULT_ATLAS)
        sc.add_argument('--manifest', default=DEFAULT_MANIFEST)
        sc.add_argument('--out', default=str(ROOT / 'work/anime_out'))
        if c in ('char', 'run'):
            sc.add_argument('--trim', action='store_true')
        if c == 'list-chars':
            sc.add_argument('--limit', type=int, default=0)
            sc.add_argument('--type', default='')
        if c == 'char':
            sc.add_argument('name')
        if c == 'run':
            sc.add_argument('--limit', type=int, default=0)
            sc.add_argument('--type', default='')
            sc.add_argument('--only', default='')
    a = ap.parse_args()
    if not a.cmd:
        ap.print_help(); return 1

    t0 = time.time()
    pck = Pck(a.pck)
    print('[pck] %d entries in %.1fs' % (len(pck.entries), time.time()-t0))

    if a.cmd == 'list-chars':
        chars = list_chars(pck, a.limit)
        for n, typ, p in chars:
            if a.type and typ != a.type:
                continue
            print('%-28s %-7s %s' % (n, typ, p))
        print('# total', len(chars))
        return 0

    # 图集懒加载
    ae = pck.find(a.atlas)
    atlas_raw = pck.read(ae)
    atlas = Atlas(atlas_raw)
    print('[atlas] loaded bytes=%d (layers decode on demand)' % len(atlas_raw))

    # 全局图集 manifest（媒体->图集真值映射，覆盖 .res 同名字段）
    manifest_obj = None
    if a.cmd in ('char', 'run'):
        me = pck.find(a.manifest if hasattr(a, 'manifest') else DEFAULT_MANIFEST)
        if me is None:
            me = pck.find(DEFAULT_MANIFEST)
        if me is not None:
            mraw = pck.read(me).decode('utf-8', 'replace')
            manifest_obj = GlobalAtlasManifest(mraw)
            print('[manifest] sources=%d  media=%d'
                  % (len(manifest_obj.source_keys), len(manifest_obj.media_rects)))
        else:
            print('[manifest] NOT FOUND, cannot resolve atlas layers!')

    if a.cmd == 'char':
        # 找到该角色 res：同名 .res 即可（父目录可能是章节名，如 .../Normal/ZombieNormal.res）
        target = None
        for e in pck.entries:
            p = e['path']
            if not p.endswith('/%s.res' % a.name):
                continue
            if any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/',
                                    '/DamagePoint/', 'StateMachine', 'ComponentSet')):
                continue
            target = e
            break
        if not target:
            print('NOT FOUND:', a.name); return 2
        m = export_character(pck, atlas, manifest_obj, target, a.out, a.trim)
        if m:
            print('[ok] %s clips=%d cell=%dx%d layers=%s (%.1fs, atlas layers loaded=%d)'
                  % (m['name'], len(m['clips']), m['cell_w'], m['cell_h'],
                     m['atlas_layers_used'], time.time()-t0, atlas.loaded()))
        else:
            print('[skip] %s (no clips/frames / not in manifest)' % a.name)
        return 0

    if a.cmd == 'run':
        chars = list_chars(pck)
        if a.type:
            chars = [c for c in chars if c[1] == a.type]
        if a.only:
            names = set(a.only.split(','))
            chars = [c for c in chars if c[0] in names]
        if a.limit:
            chars = chars[:a.limit]
        index = []
        done = skip = err = 0
        for n, typ, p in chars:
            e = pck.find(p)
            if e is None:
                continue
            try:
                m = export_character(pck, atlas, manifest_obj, e, a.out, a.trim)
            except Exception as ex:
                print('  [ERR] %s: %s' % (n, ex))
                err += 1
                if err % 10 == 0:
                    print('  ... %d done, %d skip, %d err, atlas layers=%d (%.0fs)'
                          % (done, skip, err, atlas.loaded(), time.time()-t0))
                continue
            if m:
                index.append({'name': m['name'], 'type': typ,
                              'manifest': os.path.join(a.out, m['name'], 'manifest.json'),
                              'clips': len(m['clips'])})
                done += 1
            else:
                skip += 1
            if (done + skip + err) % 25 == 0:
                print('  ... %d done, %d skip, %d err, atlas layers=%d (%.0fs)'
                      % (done, skip, err, atlas.loaded(), time.time()-t0))
        json.dump(index, open(os.path.join(a.out, '_index.json'), 'w', encoding='utf-8'),
                  ensure_ascii=False, indent=1)
        print('[done] %d characters exported, %d skipped. atlas layers loaded=%d (%.1fs)'
              % (done, skip, atlas.loaded(), time.time()-t0))
        return 0


if __name__ == '__main__':
    sys.exit(main())
