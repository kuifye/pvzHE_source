#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""compose_plant_zombies.py — 烘焙期合成「植物头僵尸」。

为什么在烘焙期做
----------------
原作 ZombieNormalPeaShooter 是一个 Sprite 场景：root 用基础僵尸的 flashAnimeData，
Head 子节点用植物的 flashAnimeData（clip 多为 HeadIdle），位置固定。
本工程的植物只有单张静态 PNG（assets/game/plant_*.png），
运行时拿不到植物动画条，所以只能在烘焙期把植物头贴到「无头身体」上，
再走正常烘焙流程 —— 运行时零改动、零额外纹理。

依赖
----
1. anime_out/<Base>/manifest.json 里要有 nohead_strips（由 anime_extract.py
   的 export_nohead 产出，即 drop 掉 anim_head1/anim_head2/anim_hair/
   anim_tongue/Zombie_mustache 后的身体条）。
2. anime_out/<Plant>/ 要有植物自己的动画条（export_plants.py 抽出）。

合成规则（像素尺度 1:1 —— 植物和僵尸共用同一张 2048×2048 Animate 图集，
像素密度天然一致，缩放反而会糊）：
  植物头内容包围盒 水平居中到 基础僵尸 head_bbox 的水平中心；
  竖直方向让植物头底部 = 基础僵尸 head_bbox 底部 + HEAD_SINK（略微压进领口，
  避免头浮在脖子上方）。

用法
  python3 compose_plant_zombies.py            # 全量
  python3 compose_plant_zombies.py --only ZombieNormalPeaShooter,ZombieImpPuffShroom
"""
import os
import re
import sys
import json
import glob
import argparse

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import variant_map

from PIL import Image, ImageChops
Image.MAX_IMAGE_PIXELS = None

ROOT = os.path.dirname(HERE)
ANIME_OUT = os.path.join(ROOT, 'work', 'anime_out')
TD_ZOMBIE_H = os.path.join(ROOT, 'native', 'src', 'orig', 'td_zombie.h')
PACKETS_JSON = os.path.join(ROOT, 'native', 'src', 'orig', 'td_packet.h.json')

# 植物头相对僵尸头部区域的缩放目标：高度不超过 head 区，宽度允许略宽一点
# （原作 Head 节点带 scale 属性，说明这里本来就允许缩放；本工程的植物原画
#  尺寸差异很大 —— 豌豆头 66×32、高坚果 85×121 —— 统一按头部区域归一化，
#  才不会出现「小头挂大僵尸」「大头压死小僵尸」。）
HEAD_TARGET_H = 1.00
HEAD_TARGET_W = 1.15

# v152：巨人（Gargantuar）要换一套。
# 上面那套 1.15 是给「普通僵尸 + 植物头」标定的，那里僵尸头 ≈ 植物，宽高
# 两个方向同时卡住，结果差不多。巨人是「小头 + 大身」，head 区只有 60 宽，
# 而植物头普遍 88~92 宽，宽度项 1.15*60/88 = 0.78 直接把脑袋压扁到七成，
# 高度项本该是 82/92 = 0.89 —— 用户看到的「忧郁菇缩成一小团」就是被这一项
# 压的。巨人这边改用「高度主导，宽度只做安全兜底」：允许宽到 head 区 1.8 倍，
# 正常植物头都由高度决定（GloomShroom 82/80 → 1.02，WallnutZ 82/78 → 1.05）。
HEAD_TARGET_H_BIG = 1.00
HEAD_TARGET_W_BIG = 1.80

# v152：个别「宽扁」植物头要单独放宽宽度上限。
# 冰瓜（WinterMelonCat 原画 136x93）挂在小猫战身上（head 区 49x47）时，宽度项
# 1.15*49/136 = 0.41 把冰瓜压成小圆球，高度项本该是 47/93 = 0.51 —— 用户说的
# 「植物头没精确对上」就是这个：小冰瓜只盖住脸，脖子下面露出一圈原头。
# 这类宽扁植物按高度定尺寸，宽度只做安全兜底（3 倍 head 宽）。
HEAD_W_ALLOW = {
    'ZombieCatWinterMelonCat': 3.00,
}
# 植物头下沉像素（相对基础僵尸 head 区底边），压一点点进领口更像「头长在身上」。
HEAD_SINK = 2.0
# 水平微调：僵尸头普遍略偏画面右下（身体前倾），植物头对齐中心即可。
HEAD_DX = 0.0

# v324b：镜像方向更正。僵尸从右侧入场向**左**走（身体朝左），pck 里植物头
# 原画朝右，所以必须 FLIP_LEFT_RIGHT 才能同向 —— 旧代码一直是对的。
# v324 一度把 ThreePeater 放进这个集合「免镜像」，结果三个豌豆头朝右、
# 僵尸倒着端枪（用户当场指出）。集合保持为空，只作为「确有同向原画」的逃生口。
PLANT_HEAD_NO_FLIP = set()

# v324b：多节点植物的「头」= 整株。只叠三个 HeadIdle 头节点时，头上没有茎，
# 玩家看到三个球悬在肩上（用户：「缩略图你只做了脑袋，没做根茎」）。
# 这些植物把 clip_groups.Body（茎 + 叶座）也叠进头层；缩放基准仍只量头部，
# 让茎按同比例自然垂到脖子下面，叶座正好坐在脖子上。
PLANT_HEAD_WITH_STEM = {'ThreePeater'}

# v324c：僵尸三线豌豆射手缺开火动作 —— 它每 1.5s 朝植物射一发豌豆，但三个
# 豌豆头从头到尾只有 Idle 口型。原作 FireComponent 在 HeadFire1 的第 6 帧
# 发弹（三个头同拍），所以 Attack 条 = 走路条前 N 帧的身体 + 三个 HeadFire
# 叠加的整株头，第 0 帧对齐到「刚吐出豌豆」那一拍。
#   variant: (身体 clip, 帧数, 头 clip 元组, 事件帧)
ATTACK_SPECS = {
    'ZombieNormalThreePeater': ('Walk1', 13,
                                ('HeadFire1', 'HeadFire2', 'HeadFire3'), 6),
}

# 这三种巨人有两个独立植物子动画（巨人头与背上小鬼头），各自带位置、
# 缩放及插入图层；普通的单静态头合成流程不能正确表示它们。
# 原场景将 anim_head1、巨人下巴、小鬼头及下巴隐藏，并未隐藏身体图层。
# v152：ZombieGargantuar 仍然留在跳过名单里，但原因换了。
# 当初（v56）是「脑袋画在身体图层里，拆不出无头身体」；v146 之后其实已经能拆
# （work/anime_out/ZombieGargantuar/ZombieGargantuar_Walk__nohead.png，377x391，
# 头真的挖空了、肩上的小鬼还在）。v152 试着放行了一次，能合成出来，但**挂头
# 位置和缩放都不对**：礼物盒掉到胸口、坚果只占肩膀一角、忧郁菇缩成一小团 ——
# 因为 per_frame 的头部框对这只「前倾 + 肩上有小鬼」的巨人算偏了，
# HEAD_TARGET_H/W 的基准也跟着偏。
# 所以先保持跳过：礼物盒 / 坚果 / 忧郁菇这三只继续用 186x193 的老合成（场上
# 要放大 1.78 倍，是 v152 里唯一没修好的一类）。要真修得先给这只巨人单独标定
# 头部框（不能沿用 head_region_frames 的差分框），别再直接放行。
COMPOSE_SKIP_BASE = ()

# v152：配方表（td_packet.h.json）里的 plant 是 gen_packet_map 按变体名猜的，
# 遇到「同名不同皮肤」就会接错源。用户逐只核对过原作场景，这里手工纠正：
#
# ZombieGargantuarWallnutZ 的原作场景（Sprite/WallnutZ/*.scn）里，root 用
# ZombieGargantuar.tres，另挂一个 AdobeAnimateSlot `WallnutZHead`，引用
# WallnutZ.tres，媒体替换是 Wallnut_bodyZ.png / ZombieNut.png —— 也就是
# 游戏内 assets/game/plants_anim/WallnutZ 里那套**绿色「僵尸坚果墙」**。
# 而 pck 的 Plant/Chapter8/WallnutZ（anime_out/WallnutZ）是紫色护目镜方块，
# 是同一个植物的另一套皮肤，接上去就是「头变成了个紫色方块」。
#
# ZombieGargantuarGloompult 同理：Gloompult 是「忧郁菇投手」（蘑菇球 + 炮管
# 两根），巨人头上只有蘑菇球本体 —— 那是 GloomShroom。
PLANT_OVERRIDE = {
    # variant: (plant, source)   source='plants_anim' 读打包后的游戏内皮肤
    'ZombieGargantuarWallnutZ': ('WallnutZ', 'plants_anim'),
    'ZombieGargantuarGloompult': ('GloomShroom', 'anime'),
}

PLANTS_ANIM = os.path.join(ROOT, 'native', 'assets', 'game', 'plants_anim')
ASSET_ZOMBIES = os.path.join(ROOT, 'native', 'assets', 'game', 'zombies')


def carry_noimp(variant, clip, odir, cw, ch, nframes):
    """把上一版资源里的 `<Clip>__noimp` 搬到新 cell 上。

    `__noimp` 是「背上小鬼被扔出去之后」换用的整帧条 —— 运行时
    zombie_sprite.c 在 imp_thrown 且状态属于 Walk/Attack/Death 时优先读它。
    这条只有这三只巨人变体有，而基础 ZombieGargantuar 的抽取结果里没有
    「挖掉 anim_imp* 图层」的版本，重新烘一版要整目录重抽（IO 太大）。
    所以这里直接取上一版数据包里的条，按新 cell 缩放搬过来：
    它只在「小鬼已经飞出去」的瞬间显示，画质要求低于主条，但不能缺 ——
    缺了运行时就落回主条，扔出去的小鬼还留在背上。
    """
    src = os.path.join(ASSET_ZOMBIES, variant)
    whole = os.path.join(src, '%s_%s__noimp.png' % (variant, clip))
    pages = sorted(glob.glob(os.path.join(src, '%s_%s__noimp__part*.png' % (variant, clip))))
    if os.path.isfile(whole):
        strip = Image.open(whole).convert('RGBA')
        oh = strip.height
        # 整条格式没有帧宽记录，按已知的旧 cell 高度推不了；用帧数反推
        iw = strip.width // max(1, nframes)
        n_old = nframes
    elif pages:
        ims = [Image.open(p).convert('RGBA') for p in pages]
        wide = max(im.width for im in ims)
        old_fw = wide / 4.0
        total = sum(im.width for im in ims)
        n_old = int(round(total / old_fw))
        oh = ims[0].height
        if n_old <= 0 or oh <= 0:
            return None
        strip = Image.new('RGBA', (int(round(old_fw)) * n_old, oh), (0, 0, 0, 0))
        x = 0
        for im in ims:
            strip.paste(im, (x, 0))
            x += im.width
        iw = int(round(old_fw))
    else:
        return None
    frames = []
    for i in range(min(n_old, nframes)):
        f = strip.crop((i * iw, 0, (i + 1) * iw, oh))
        frames.append(f.resize((cw, ch), Image.LANCZOS))
    if not frames:
        return None
    out = Image.new('RGBA', (cw * len(frames), ch), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        out.paste(f, (i * cw, 0))
    fp = os.path.join(odir, '%s_%s__noimp.png' % (variant, clip))
    out.save(fp)
    return '%s/%s_%s__noimp.png' % (variant, variant, clip)


def rel2local(s):
    """manifest 里的 strip 字段可能是 Windows 反斜杠（本地跑过导出）。"""
    return s.replace('\\', '/')


def load_manifest(folder):
    p = os.path.join(ANIME_OUT, folder, 'manifest.json')
    if not os.path.isfile(p):
        return None
    return json.load(open(p, encoding='utf-8'))


def load_strip(folder, mp, key, sub='clips'):
    d = (mp.get(sub) or {}).get(key)
    if not d:
        return None
    p = os.path.join(ANIME_OUT, rel2local(d['strip']))
    if not os.path.isfile(p):
        return None
    im = Image.open(p).convert('RGBA')
    cw, ch = int(mp['cell_w']), int(mp['cell_h'])
    n = int(d.get('frames', 0)) or max(1, im.width // max(1, cw))
    return [im.crop((i * cw, 0, (i + 1) * cw, ch)) for i in range(n)], d


def load_head_frames(folder, mp, keys):
    """v324：按 clip 列表取植物头帧；多条时逐帧 alpha 叠加。

    多物理头（ThreePeater 的 HeadIdle1/2/3）在 pck 里是三个独立节点，
    各自一条 80x84 的条，每帧只有自己那个头。叠加后才是「三个头同时
    在各自位置」，也才有三个头各自的 Idle 晃动 —— 单取一条会只剩一个头，
    取 BodyIdle 会连茎叶一起贴上去（旧版就是这个）。
    """
    if not keys:
        return None
    if len(keys) == 1:
        return load_strip(folder, mp, keys[0])
    parts = []
    for k in keys:
        got = load_strip(folder, mp, k)
        if got:
            parts.append(got[0])
    if not parts:
        return None
    if len(parts) == 1:
        return parts[0], mp['clips'][keys[0]]
    count = max(len(p) for p in parts)
    frames = []
    for i in range(count):
        cell = Image.new('RGBA', parts[0][0].size, (0, 0, 0, 0))
        for p in parts:
            cell.alpha_composite(p[i % len(p)])
        frames.append(cell)
    return frames, mp['clips'][keys[0]]


# v98：死亡条不贴植物头。
# 原作植物头是一个独立 Head 子节点，僵尸血量归零（DamagePoint Head）时
# 头部节点立刻隐藏/抛出，尸体上没有头。早期合成对所有 clip 一视同仁地
# 贴头，而且死亡 clip 的 head_region 求不出来（full 与 nohead 都是无头）
# 就回退到「站立姿态的 head_bbox」—— 结果身体倒下了，植物头还钉在站立时
# 的头部坐标上，玩家看到的就是「切倒地动画的头一秒，头还留在原地一会」。
# 现在死亡类 clip 直接输出无头身体条，头在死亡首帧就消失。
_DEATH_CLIP_RE = re.compile(r'(death|^die$|die$)', re.I)


def is_death_clip(clip):
    return bool(_DEATH_CLIP_RE.search(clip or ''))


def _head_bbox_one(full, nohead):
    """单帧：alpha(full) - alpha(nohead) == 该帧头部图层覆盖的像素。"""
    a1 = full.getchannel('A').point(lambda v: 255 if v > 8 else 0)
    a0 = nohead.getchannel('A').point(lambda v: 255 if v > 8 else 0)
    return ImageChops.subtract(a1, a0).getbbox()


def head_region(full_frames, nohead_frames):
    """由「完整身体条」与「无头身体条」的 alpha 差求头部区域包围盒。

    这两条用的是同一个 cell、同一批帧，唯一区别是后者多 drop 了头部图层，
    所以 alpha(full) - alpha(nohead) 精确等于「头部图层覆盖的像素」——
    比从 manifest 读 head_bbox 更准（逐 clip 自适应，死亡/倒地姿势也能跟上），
    也不需要额外记录数据。

    注意：本函数返回的是整条 clip 的**并集**，横向/纵向都会被走路时头部的
    上下起伏撑大。它只适合用来定「头部尺寸基准」，不要再拿它当每一帧的
    锚点 —— v145 之前正是这么做的，结果植物头被钉死在并集底边，整条走路
    动画里脑袋浮在脖子上方、跟身体脱节（用户反馈的「没真正连上脑袋节点」）。
    """
    x0 = y0 = 10 ** 9
    x1 = y1 = -1
    for f, n in zip(full_frames, nohead_frames):
        bb = _head_bbox_one(f, n)
        if not bb:
            continue
        x0 = min(x0, bb[0]); y0 = min(y0, bb[1])
        x1 = max(x1, bb[2]); y1 = max(y1, bb[3])
    if x1 < 0:
        return None
    return (x0, y0, x1, y1)


def head_region_frames(full_frames, nohead_frames):
    """v145：逐帧头部锚点。

    原作里植物头是挂在 Head 子节点上的，走路/啃食时头节点每帧都在动；
    烘焙期没有节点概念，但「完整帧 - 无头帧」的 alpha 差恰好就是该帧
    头部图层的位置，等价于把植物头重新挂回 head 节点。返回逐帧 bbox
    （None 表示该帧没有头图层，例如某些倒地帧），由调用方逐帧定位。
    """
    out = []
    for f, n in zip(full_frames, nohead_frames):
        out.append(_head_bbox_one(f, n) if f is not None else None)
    return out


def buried_frames(boxes, bodies, head_bbox, stand, cell_h):
    """v322：把「僵尸整个人埋进土里」的帧改锚到土堆顶。

    钻地矿工的 Dig 段，基座僵尸只剩一坨土 + 一把镐子露在地面上，完整帧与
    无头帧几乎同像素（差分只剩土堆内部几个点），head_region_frames 求出的
    框又小又偏上；再经 align_head_boxes 一拉，植物头就飞到土堆上方 70px 的
    半空、缩放还被压到 0.4 倍 —— 用户报的「钻地时头飘在半空、还特别小」。

    判定：身体包围盒底边贴着站立脚底线（土堆就压在地面上），且高度不到
    站立高度的 35%（人已经看不见了）。这类帧改用土堆顶定锚：
    头底 = 身体包围盒顶边（再吃 HEAD_SINK），水平居中，尺寸按站立头框，
    于是头和镐子一样贴着地面，土堆仍露在下面。
    """
    if not boxes or not stand or not head_bbox:
        return boxes
    ground = float(stand[3])
    stand_h = max(1.0, float(stand[3]) - float(stand[1]))
    hw = float(head_bbox[2]) - float(head_bbox[0])
    hh = float(head_bbox[3]) - float(head_bbox[1])
    out = []
    for b, body in zip(boxes, bodies):
        ab = None
        if body is not None:
            ab = body.getchannel('A').point(lambda v: 255 if v > 8 else 0).getbbox()
        if (ab and abs(ab[3] - ground) < 0.12 * cell_h
                and (ab[3] - ab[1]) < 0.35 * stand_h):
            cx = (ab[0] + ab[2]) * 0.5
            out.append((cx - hw * 0.5, ab[1] - hh, cx + hw * 0.5, ab[1]))
        else:
            out.append(b)
    return out


def median_bbox(boxes):
    """逐边取中位数，得到不受单帧突变影响的「典型头部框」。"""
    valid = [b for b in boxes if b]
    if not valid:
        return None
    return tuple(sorted(b[k] for b in valid)[len(valid) // 2] for k in range(4))


def align_head_boxes(boxes, true_bbox):
    """v152：把逐帧 alpha 差分框校正到「真实头框」的坐标系上。

    差分框有个系统性缺陷：只统计「完整帧有、无头帧没有」的像素。凡是头部
    下半截与身体/围巾/护甲重叠的地方，无头帧那块像素还在（那是衣服），
    差分就算不到 —— 头框整体偏高、偏窄，植物头于是挂在脖子上面一截，
    还会左右偏（用户报的「冰瓜猫战士植物头没精确对上」）。

    manifest 的 head_png.bbox 是从**头部图层**直接栅格化的真实头框
    （extraction='source_layers'），但它只有一帧。所以这里拿它当基准：
    在逐帧差分框里找尺寸最接近它的那一帧做对齐基准，其余帧沿用差分框的
    位移（动作还是逐帧跟的）。

    实测偏差并非全局常量：猫战士 +9,+7；鬼影跳棋 0,+15；橄榄球系 +8,-7；
    还有一半变体是 0,0（头部完全凸出，差分本来就准）。所以只能逐角色校正。
    """
    valid = [(i, b) for i, b in enumerate(boxes) if b]
    if not valid or not true_bbox:
        return boxes
    tw = true_bbox[2] - true_bbox[0]
    th = true_bbox[3] - true_bbox[1]
    _, ref = min(valid, key=lambda ib: (abs((ib[1][2] - ib[1][0]) - tw)
                                        + abs((ib[1][3] - ib[1][1]) - th)))
    dx = true_bbox[0] - ref[0]
    dy = true_bbox[1] - ref[1]
    # v322：偏移超过半个头，说明「尺寸最接近」的那一帧只是巧合 —— 钻地/跳水/
    # 上浮/跳跃这类特殊姿势的差分框尺寸刚好接近真实头框，位置却完全不同，
    # 拿它当基准校正只会把植物头甩到半个身位之外（实测：钻地矿工 Drill2
    # dx=-67、海豚跳水 dx=+83、坚果队长跳跃 dx=+147）。这种时候宁可不校正。
    if abs(dx) > tw * 0.5 or abs(dy) > th * 0.5:
        return boxes
    if abs(dx) < 1 and abs(dy) < 1:
        return boxes
    return [(b[0] + dx, b[1] + dy, b[2] + dx, b[3] + dy) if b else None
            for b in boxes]


def load_plants_anim(folder, clip='Idle'):
    """读打包后的游戏内植物动画（assets/game/plants_anim/<folder>/）。

    这些是 `__partNNN` 分页（每页 4 帧，末页可能不足），要拼回整条再按帧宽切。
    皮肤系统下同一个植物名可能有多套美术，这里读到的才是**游戏里真正显示**
    的那套 —— 例如 WallnutZ：pck 的 character .res 是紫色护目镜方块，
    而游戏内是绿色「僵尸坚果墙」。
    """
    d = os.path.join(PLANTS_ANIM, folder)
    pages = sorted(glob.glob(os.path.join(d, '%s__part*.png' % clip)))
    if not pages:
        return None
    ims = [Image.open(p).convert('RGBA') for p in pages]
    wide = max(im.width for im in ims)
    fw = wide / 4.0                      # 每页 4 帧；末页不足时也按这个宽度切
    if fw <= 0:
        return None
    total = sum(im.width for im in ims)
    n = int(round(total / fw))
    h = ims[0].height
    strip = Image.new('RGBA', (int(round(fw)) * n, h), (0, 0, 0, 0))
    x = 0
    for im in ims:
        strip.paste(im, (x, 0))
        x += im.width
    iw = int(round(fw))
    return [strip.crop((i * iw, 0, (i + 1) * iw, h)) for i in range(n)], \
           {'frames': n, 'cell': (iw, h)}


def _save_layer_strip(odir, variant, clip, suffix, frames, cw, ch):
    """把一叠 cell 帧写成 <Variant>_<Clip><suffix>.png（与 body 同 cell 同帧序）。"""
    if not frames:
        return None
    strip = Image.new('RGBA', (cw * len(frames), ch), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        strip.paste(f, (i * cw, 0))
    fp = os.path.join(odir, '%s_%s%s.png' % (variant, clip, suffix))
    strip.save(fp)
    return '%s/%s_%s%s.png' % (variant, variant, clip, suffix)


def compose_one(variant, recipe, verbose=True):
    base = recipe['base']
    plant = recipe['plant']
    src_kind = 'anime'
    ov = PLANT_OVERRIDE.get(variant)
    if ov:
        plant, src_kind = ov
        if plant != recipe['plant']:
            print('  [fix] %s: 植物 %s -> %s（同名不同皮肤 / 投手 vs 本体）'
                  % (variant, recipe['plant'], plant))
    if base in COMPOSE_SKIP_BASE:
        print('  [skip] %s: 基础 %s 的头画在身体图层里，无法做无头身体' % (variant, base))
        return None
    bmp = load_manifest(base)
    if not bmp:
        print('  [skip] %s: 基础 %s 无 manifest' % (variant, base))
        return None
    nohead = bmp.get('nohead_strips') or {}
    if not nohead:
        print('  [skip] %s: 基础 %s 没有 nohead_strips（需重新抽取）' % (variant, base))
        return None
    hb_global = bmp.get('head_bbox')

    pclip = 'Idle'
    if src_kind == 'plants_anim':
        got = load_plants_anim(plant, pclip)
        pmp = None
    else:
        pmp = load_manifest(plant)
        if not pmp:
            print('  [skip] %s: 植物 %s 无 manifest' % (variant, plant))
            return None
        # v324：多节点植物（ThreePeater 三个豌豆头）要叠加多条，不能只取一条。
        pclips = variant_map.plant_head_clips(pmp)
        pclip = '+'.join(pclips) if pclips else None
        got = load_head_frames(plant, pmp, pclips) if pclips else None
    if not got:
        print('  [skip] %s: 植物 %s 无可用 clip' % (variant, plant))
        return None
    pframes, _pinfo = got
    recipe['plant_head'] = pclip
    # v324b：头层带上茎。mframes 只用于量缩放（纯头），pframes 才是贴上去的
    # 整株（茎 + 叶座 + 各头节点），否则三个头会悬空。
    mframes = pframes
    if pmp is not None and plant in PLANT_HEAD_WITH_STEM:
        bclips = list((pmp.get('clip_groups') or {}).get('Body') or [])
        whole = load_head_frames(plant, pmp, bclips + list(pclips)) if bclips else None
        if whole:
            pframes = whole[0]
            recipe['plant_head'] = '+'.join(bclips + list(pclips))
    # 巨人用小头大身，宽度项会把植物头压扁 —— 换一套「高度主导」的基准。
    is_big = base.startswith('ZombieGargantuar')
    th = HEAD_TARGET_H_BIG if is_big else HEAD_TARGET_H
    tw = HEAD_TARGET_W_BIG if is_big else HEAD_TARGET_W
    tw = HEAD_W_ALLOW.get(variant, tw)

    cw, ch = int(bmp['cell_w']), int(bmp['cell_h'])

    odir = os.path.join(ANIME_OUT, variant)
    os.makedirs(odir, exist_ok=True)

    out_clips = {}
    plant_head_strips = {}
    nohead_strips = {}
    n_ok = 0
    walk_ref = None
    for clip in sorted(nohead):
        bf, binfo = load_strip(base, bmp, clip, 'nohead_strips')
        ff, _finfo = load_strip(base, bmp, clip, 'clips')
        if not bf:
            continue
        # v98：死亡类 clip 用无头身体条原样输出（不贴植物头）。
        # 死亡首帧就没有头，切换倒地动画的瞬间头立刻消失。
        if is_death_clip(clip):
            frames = [body.copy() for body in bf]
            if not frames:
                continue
            strip = Image.new('RGBA', (cw * len(frames), ch), (0, 0, 0, 0))
            for i, f in enumerate(frames):
                strip.paste(f, (i * cw, 0))
            fp = os.path.join(odir, '%s_%s.png' % (variant, clip))
            strip.save(fp)
            carry_noimp(variant, clip, odir, cw, ch, len(frames))
            # 死亡动作本身就是「无头身体」，__nohead 与主体条同像素；
            # 不再单独写，运行时找不到 __nohead 时自然退回整帧条。
            src = bmp['clips'].get(clip, {})
            out_clips[clip] = {
                'strip': '%s/%s_%s.png' % (variant, variant, clip),
                'frames': len(frames),
                'fps': src.get('fps', bmp.get('fps', 12.0)),
                'loop': bool(src.get('loop', False)),
                'frame0': src.get('frame0', 0),
                'frame1': src.get('frame1', len(frames) - 1),
                'events': src.get('events', []),
            }
            n_ok += 1
            continue
        if not ff or len(ff) != len(bf):
            # 没有完整条就没法求头部区域，退回 manifest 的整体 head_bbox
            ff = [None] * len(bf)
        # v145：尺寸基准取典型帧（逐边中位数），位置基准逐帧跟随 head 图层。
        # 旧版把整条 clip 的并集框当成每一帧的锚点，头被钉死在并集底边，
        # 于是整条走路动画里植物头浮在领口上方、不跟着身体起伏。
        per_frame = head_region_frames(ff, bf)
        head_png = bmp.get('head_png') or {}
        per_frame = align_head_boxes(per_frame, head_png.get('bbox'))
        # v322：埋土帧（整个人在土里）改锚到土堆顶，头跟着镐子一起贴地。
        per_frame = buried_frames(per_frame, bf, head_png.get('bbox'),
                                  bmp.get('stand'), float(ch))
        hb_ref = median_bbox(per_frame) or head_region(ff, bf) or hb_global
        if not hb_ref:
            continue
        hw = max(1.0, hb_ref[2] - hb_ref[0])
        hh = max(1.0, hb_ref[3] - hb_ref[1])
        # 缩放只按典型框算一次，避免逐帧框宽高抖动导致脑袋忽大忽小。
        head_art = [pframes[i % len(pframes)] for i in range(len(bf))]
        # v324b：缩放只量头部（不含茎），茎按同比例延伸出头部框。
        m_art = [mframes[i % len(mframes)] for i in range(len(bf))] if mframes else head_art
        first_bb = m_art[0].getchannel('A').getbbox() if m_art else None
        sc = None
        if first_bb:
            w0, h0 = first_bb[2] - first_bb[0], first_bb[3] - first_bb[1]
            sc = min(th * hh / max(1, h0),
                     tw * hw / max(1, w0))
            # 下限保持 0.35：这个夹取只影响「植物原画远大于僵尸头」的极端情况，
            # 巨人这边由 HEAD_TARGET_*_BIG 决定（GloomShroom 1.02、WallnutZ 1.05、
            # PresentBox 0.89），不会碰到下限。
            sc = max(0.35, min(2.5, sc))
        if variant in ATTACK_SPECS and clip == ATTACK_SPECS[variant][0]:
            walk_ref = (list(bf), list(per_frame), sc, hb_ref)
        frames = []
        # v146：植物头独立成层。合成条仍保留「身体+头」的完整版（老路径兜底），
        # 另外单独落两条与 body 同 cell、同帧序的层：
        #   __nohead    = 纯身体（基础僵尸的 nohead 条）
        #   __planthead = 只有植物头，位置就是它贴在 cell 里的位置（零偏移=正常挂着）
        # 这样运行时可以按 body -> planthead -> 头部护甲 的顺序叠，
        # 也才能做「头爆炸/头飞出、身体不动」这类独立演出。
        head_cells = []
        for i, body in enumerate(bf):
            f = body.copy()
            cell = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
            head = head_art[i]
            bb = head.getchannel('A').getbbox()
            if bb:
                # 植物原画朝右、僵尸身体朝左，只镜像头，身体与锚点不动。
                # v324b：除非植物在 PLANT_HEAD_NO_FLIP 里（当前为空集）。
                h = head.crop(bb)
                if plant not in PLANT_HEAD_NO_FLIP:
                    h = h.transpose(Image.FLIP_LEFT_RIGHT)
                if sc is not None and abs(sc - 1.0) > 0.02:
                    h = h.resize((max(1, int(round(h.width * sc))),
                                  max(1, int(round(h.height * sc)))), Image.LANCZOS)
                # 该帧 head 图层的底边 = 脖子位置；头底压进领口 HEAD_SINK。
                hb = per_frame[i] or hb_ref
                cx = (hb[0] + hb[2]) * 0.5 + HEAD_DX
                by = hb[3] + HEAD_SINK
                ox = int(round(cx - h.width * 0.5))
                oy = int(round(by - h.height))
                f.paste(h, (ox, oy), h)
                cell.paste(h, (ox, oy), h)
            frames.append(f)
            head_cells.append(cell)
        if not frames:
            continue
        strip = Image.new('RGBA', (cw * len(frames), ch), (0, 0, 0, 0))
        for i, f in enumerate(frames):
            strip.paste(f, (i * cw, 0))
        fp = os.path.join(odir, '%s_%s.png' % (variant, clip))
        strip.save(fp)
        _save_layer_strip(odir, variant, clip, '__nohead', bf, cw, ch)
        _save_layer_strip(odir, variant, clip, '__planthead', head_cells, cw, ch)
        # 这三只巨人的「小鬼扔出后」整帧条没有新源，从上一版资源搬过来。
        carry_noimp(variant, clip, odir, cw, ch, len(frames))
        nohead_strips[clip] = {
            'strip': '%s/%s_%s__nohead.png' % (variant, variant, clip),
            'frames': len(bf),
        }
        plant_head_strips[clip] = {
            'strip': '%s/%s_%s__planthead.png' % (variant, variant, clip),
            'frames': len(head_cells),
        }
        src = bmp['clips'].get(clip, {})
        out_clips[clip] = {
            'strip': '%s/%s_%s.png' % (variant, variant, clip),
            'frames': len(frames),
            'fps': src.get('fps', bmp.get('fps', 12.0)),
            'loop': bool(src.get('loop', False)),
            'frame0': src.get('frame0', 0),
            'frame1': src.get('frame1', len(frames) - 1),
            'events': src.get('events', []),
        }
        n_ok += 1

    # v324c：开火条（见 ATTACK_SPECS）。放在主循环之后，复用 Walk1 的
    # 头部锚点 per_frame 与缩放 sc —— 走路帧与 Idle 帧的头位置一致，
    # 只有口型换成 HeadFire，所以玩家看到的是「边走边张嘴吐豌豆」。
    if variant in ATTACK_SPECS and walk_ref and pmp is not None:
        _bc, _nf, _fire, _ev = ATTACK_SPECS[variant]
        bf_a, per_a, sc_a, hb_a = walk_ref
        bclips_a = list((pmp.get('clip_groups') or {}).get('Body') or [])
        whole_a = load_head_frames(plant, pmp, bclips_a + list(_fire)) if _fire else None
        if whole_a and sc_a:
            art = whole_a[0][_ev:]
            if len(art) < _nf:
                art = art + [art[-1]] * (_nf - len(art))
            a_frames = []
            a_heads = []
            a_body = []
            for i in range(_nf):
                body = bf_a[i % len(bf_a)]
                a_body.append(body)
                f = body.copy()
                cell = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
                head = art[i]
                bb = head.getchannel('A').getbbox()
                if bb:
                    h = head.crop(bb)
                    if plant not in PLANT_HEAD_NO_FLIP:
                        h = h.transpose(Image.FLIP_LEFT_RIGHT)
                    if abs(sc_a - 1.0) > 0.02:
                        h = h.resize((max(1, int(round(h.width * sc_a))),
                                      max(1, int(round(h.height * sc_a)))), Image.LANCZOS)
                    hb = per_a[i % len(per_a)] or hb_a
                    cx = (hb[0] + hb[2]) * 0.5 + HEAD_DX
                    by = hb[3] + HEAD_SINK
                    ox = int(round(cx - h.width * 0.5))
                    oy = int(round(by - h.height))
                    f.paste(h, (ox, oy), h)
                    cell.paste(h, (ox, oy), h)
                a_frames.append(f)
                a_heads.append(cell)
            strip = Image.new('RGBA', (cw * _nf, ch), (0, 0, 0, 0))
            for i, f in enumerate(a_frames):
                strip.paste(f, (i * cw, 0))
            strip.save(os.path.join(odir, '%s_Attack.png' % variant))
            _save_layer_strip(odir, variant, 'Attack', '__nohead', a_body, cw, ch)
            _save_layer_strip(odir, variant, 'Attack', '__planthead', a_heads, cw, ch)
            out_clips['Attack'] = {
                'strip': '%s/%s_Attack.png' % (variant, variant),
                'frames': _nf,
                'fps': float(bmp.get('fps', 12.0)),
                'loop': False,
                'frame0': 0,
                'frame1': _nf - 1,
                'events': [],
            }
            nohead_strips['Attack'] = {
                'strip': '%s/%s_Attack__nohead.png' % (variant, variant),
                'frames': _nf,
            }
            plant_head_strips['Attack'] = {
                'strip': '%s/%s_Attack__planthead.png' % (variant, variant),
                'frames': _nf,
            }
            n_ok += 1
            print('  [attack] %s: %d 帧（头=%s 第 %d 帧起）'
                  % (variant, _nf, '+'.join(_fire), _ev))

    if not out_clips:
        print('  [skip] %s: 合成后没有任何 clip' % variant)
        return None

    man = {
        'name': variant,
        'path': bmp.get('path', ''),
        'type': 'zombie',
        'anime_file': bmp.get('anime_file', ''),
        'fps': bmp.get('fps', 12.0),
        'frame_max': max(c['frames'] for c in out_clips.values()),
        'cell_w': cw,
        'cell_h': ch,
        # 站立姿态包围盒要跟着继承：烘焙脚本用它算 world_h / foot_y / ref_cx
        # （归一化体型 + 钉脚底线）。合成产物如果丢了 stand，运行时
        # zombie_sprite_world_h() 会返回 0，僵尸回退成按 physique 硬给的
        # 固定高度 —— 这正是 v56 里 ZombieGargantuarGloompult /
        # PresentBox / WallnutZ 被画成普通僵尸大小、脚还浮空的原因。
        'stand': bmp.get('stand'),
        'pivot': bmp.get('pivot', [cw / 2.0, float(ch)]),
        'atlas_layers_used': bmp.get('atlas_layers_used', []),
        'clip_groups': bmp.get('clip_groups', {}),
        # v146：植物头独立成层（运行时 drawOrder：身体 -> 植物头 -> 头部护甲）。
        # bake_plant_head_layers.py 按这两张表把层条按 body 的 cell 落盘。
        'nohead_strips': nohead_strips,
        'plant_head_strips': plant_head_strips,
        'events': [],
        'decor': {
            'kind': 'plant',
            'base': base,
            'plant': plant,
            'plant_head': pclip,
            'head_bbox': hb,
            'composed': True,
        },
        'clips': out_clips,
    }
    json.dump(man, open(os.path.join(odir, 'manifest.json'), 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    if verbose:
        print('  [ok] %-32s = %-14s + %-16s  %d clips (head clip=%s)'
              % (variant, base, plant, n_ok, pclip))
    return man


def main():
    global ANIME_OUT
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=ANIME_OUT)
    ap.add_argument('--only', default='')
    ap.add_argument('--td-zombie', default=TD_ZOMBIE_H)
    a = ap.parse_args()
    ANIME_OUT = a.out

    names = variant_map.read_zombie_names(a.td_zombie)
    # 直接用 gen_packet_map.py 落下的配方 json，保证三个工具对「谁是植物头变体」
    # 的判断完全一致（否则 compose 与 bake 可能各自解析出不同结果）。
    recipes = variant_map.load_packet_json(PACKETS_JSON)
    if not recipes:
        zd, pd = variant_map.scan_manifests(ANIME_OUT)
        recipes = variant_map.resolve_all(names, zd, pd, {})
    for n in names:
        recipes.setdefault(n, {'kind': 'none'})
    targets = {v: r for v, r in recipes.items() if r.get('kind') == 'plant'}
    if a.only:
        want = set(x.strip() for x in a.only.split(',') if x.strip())
        targets = {v: r for v, r in targets.items() if v in want}
    print('[compose] 植物头变体 %d 个' % len(targets))
    ok = skip = 0
    for v in sorted(targets):
        if compose_one(v, targets[v]):
            ok += 1
        else:
            skip += 1
    print('[compose] 完成：合成 %d 个，跳过 %d 个' % (ok, skip))
    return 0


if __name__ == '__main__':
    sys.exit(main())
