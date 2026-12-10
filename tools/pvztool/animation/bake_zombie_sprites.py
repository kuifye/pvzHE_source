#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_zombie_sprites.py — 把已抽取的僵尸精灵条烘焙成 Vita 能用的资源 + 索引。

前置：
  extract_all_zombies.py 已从 pck 抽出每个僵尸的 Adobe Animate 精灵条到
  work/anime_out/<Folder>/<Folder>_<Clip>.png + manifest.json；
  compose_plant_zombies.py 已把「植物头变体」合成成自己的目录。

本脚本：
  1. 读 native/src/orig/td_zombie.h 的 TD_ZOMBIE_DEFS 顺序，拿到 198 种僵尸名。
  2. 扫描 anime_out 下所有 type==zombie 的文件夹，建立 小写名->文件夹 映射。
  3. 对每种僵尸：读 manifest，把 clip 按名字归类到 WALK/EAT/DEATH
     （Idle / Swim 等暂不用），用 PIL 把每条精灵条降采样到 cell_h=TARGET，
     存到 native/assets/game/zombies/<Folder>/。
     护甲装饰层（<Base>_<Clip>__armor_<kind>.png）用同样的缩放一并落盘，
     运行时由 draw_zombie_sprite 按同帧号叠加。
  4. 生成 native/src/animation/zombie_sprites_data.h：ZSCLIP[]（所有条）+
     ZSPR[ZS_COUNT]（每种僵尸的 clip 区间 + 画布尺寸 + pivot + 护甲后缀）。
     C 端 draw_zombie_sprite() 据此懒加载绘制；folder==NULL 的僵尸回退共享图。

变体僵尸（路障/铁桶/植物头）的「用哪个目录 / 要不要叠护甲」由
native/src/orig/td_packet.h.json（tools/gen_packet_map.py 产出）决定。

用法：python3 bake_zombie_sprites.py

2026-11-05 保护（见 handle_bake/README.md）：
  输出目标指向正式源时，HANDMADE_DIRS.json 冻结的 67 个手工变体目录跳过写入；
  zombie_sprites_data.h / zombie_clip_catalog.h 默认禁止覆写。
  把 --assets-out / --data-header / --catalog-header 全部指到 work/ 候选目录即可
  正常做全量重烘焙；确需写回正式源索引加 --allow-index-rebuild（自动先备份）。
"""
import os, re, json, sys
from PIL import Image
# 自抽取资源可信，关闭 PIL 的解压炸弹像素上限检查（部分精灵条可达 2.5 亿像素，
# 仅用于降采样到 64px 高度，缩放后体积极小）。
Image.MAX_IMAGE_PIXELS = None

from pvztool.paths import ROOT
HERE = ROOT.as_posix()
TD_ZOMBIE_H = HERE + '/native/src/orig/td_zombie.h'
ANIME_OUT   = HERE + '/work/anime_out'
OUT_ASSETS = HERE + '/native/assets/game/zombies'
DATA_H      = HERE + '/native/src/animation/zombie_sprites_data.h'
RECIPES     = HERE + '/native/src/orig/td_packet.h.json'

# ---- 2026-11-05 人工烘焙保护区：防止全量重烘焙覆盖不可重建素材 ----------
#   handle_bake/zombie_handmade/HANDMADE_DIRS.json 冻结了 67 个 v76/v77 手工变体目录，
#   主烘焙产不出它们；zombie_sprites_data.h / zombie_clip_catalog.h 也是手工合并版
#   （ZSCLIP 785 / ZS_COUNT 199），重建会与 TD_ZOMBIE_DEFS[type] 全盘错位。
#   保护只在「输出目标指向正式源」时开启；输出到 work/ 的候选烘焙完全不受影响。
PROD_OUT_ASSETS = OUT_ASSETS
PROD_DATA_H = DATA_H
PROD_CATALOG_H = HERE + '/native/src/animation/zombie_clip_catalog.h'
HANDMADE_DIRS_JSON = HERE + '/handle_bake/zombie_handmade/HANDMADE_DIRS.json'
GUARD = {'active': False, 'dirs': set(), 'skipped': set()}


def load_handmade_dirs():
    """读冻结名单；读不到时不阻断烘焙，但要显式告警。"""
    try:
        with open(HANDMADE_DIRS_JSON, encoding='utf-8') as f:
            return set(json.load(f).get('directories', []))
    except (OSError, ValueError) as e:
        print('[bake] WARN 读不到手工层冻结名单 (%s): %s' % (HANDMADE_DIRS_JSON, e),
              file=sys.stderr)
        return set()


def asset_write_allowed(folder):
    """冻结名单内的变体目录一律不写正式源贴图。"""
    if not GUARD['active']:
        return True
    if folder in GUARD['dirs']:
        GUARD['skipped'].add(folder)
        return False
    return True


def backup_index_headers(paths):
    """显式允许重建索引前，把现行手工合并版留一份到保护区。"""
    import shutil
    import time
    stamp = time.strftime('%Y%m%d-%H%M%S')
    dst_dir = os.path.join(HERE, 'handle_bake', 'rebake_reference',
                           'pre-rebuild-' + stamp)
    for p in paths:
        if p and os.path.isfile(p):
            os.makedirs(dst_dir, exist_ok=True)
            shutil.copy2(p, os.path.join(dst_dir, os.path.basename(p)))
    if os.path.isdir(dst_dir):
        print('[bake] 已备份现行索引头 -> %s' % dst_dir)


def check_index_guard(args):
    """写盘前的总闸：正式源索引默认禁止覆写；纯候选输出完全放行。"""
    if args.allow_index_rebuild:
        GUARD['active'] = False
        backup_index_headers((DATA_H, args.catalog_header))
        print('[bake] --allow-index-rebuild：已放开保护（记得随后跑 '
              'pvztool.animation.zombie_handmade restore --apply）')
        return
    prod = (os.path.abspath(PROD_OUT_ASSETS), os.path.abspath(PROD_DATA_H),
            os.path.abspath(PROD_CATALOG_H))
    cur = (os.path.abspath(OUT_ASSETS), os.path.abspath(DATA_H),
           os.path.abspath(args.catalog_header))
    writing_prod = any(a == b for a, b in zip(cur, prod))
    GUARD['active'] = writing_prod
    if not writing_prod:
        return
    GUARD['dirs'] = load_handmade_dirs()
    print('[bake] 手工层保护开启：%d 个冻结目录跳过贴图写入。' % len(GUARD['dirs']))
    if cur[1] == prod[1] or cur[2] == prod[2]:
        print('ERROR: 本次会把 zombie_sprites_data.h / zombie_clip_catalog.h 写回正式源。\n'
              '       现行是手工合并版（ZSCLIP 785 / ZS_COUNT 199）；全量重建会让\n'
              '       ZSPR[type] 与 TD_ZOMBIE_DEFS[type] 全盘错位、静态断言失败。\n'
              '       请把三个输出都指到 work/ 的候选目录：\n'
              '         --assets-out work/<dir>/zombies\n'
              '         --data-header work/<dir>/zombie_sprites_data.h\n'
              '         --catalog-header work/<dir>/zombie_clip_catalog.h\n'
              '       确需重建正式源索引时显式加 --allow-index-rebuild（会先备份现行表，\n'
              '       之后必须跑 pvztool.animation.zombie_handmade restore --apply 回放）。\n'
              '       详见 handle_bake/README.md。',
              file=sys.stderr)
        sys.exit(2)
# ---------------------------------------------------------------------------
TARGET      = 96    # 降采样目标 cell 高度（px）——**兜底值**，实际按体型自适应，
                    # 见 target_for()：烘焙像素密度要跟着角色在屏幕上的实际尺寸走，
                    # 否则巨人（站立 258 art px）会被压到 96px 再放大 6 倍，糊成一团。
# 艺术像素 -> 世界单位。**1:1**，不做任何压缩。
#
# 标定依据（v58 修正，此前误取 0.8，导致全场僵尸小了 20%）：
#   1) 原作 AdobeAnimateSprite 绘制时不设任何 zoom，动画美术像素直接就是
#      世界像素；反编译源码里全篇只有镜像用的 Scale.X = ±1，唯一的数值
#      缩放是舞王 Disco 的 Scale(0.8, Y)——那是「横向压瘦 20%」的艺术处理，
#      Y 轴原样保留，不是整体缩尺。
#   2) 植物侧交叉验证：豌豆射手 cell 73 art px 高，移植版 draw_plant_at()
#      按 70 世界单位绘制（内容区 1:1），场上观感正确 —— 说明世界单位就是
#      逻辑像素，僵尸没理由单独乘 0.8。
#   3) 世界坐标本身也是 PvZ 逻辑像素：CELL_W=80 / CELL_H=98，与
#      CharacterHitBoxDefinition.AabbShapeUtil.DefaultAreaSize = (80,80) 一致。
# 系数必须对所有僵尸一致，才能保住「小鬼小、巨人大、小车躺着、飞机扁平」
# 这些相对大小；按体型强行拉齐会把魔法幽灵也画成正常僵尸那么高。
ART2WORLD   = 1.0
# 烘焙像素高 = 屏幕显示高 × 这个系数。0.75 表示纹理按 3/4 分辨率存、
# 绘制时放大 1.33 倍 —— 肉眼几乎看不出，但纹理内存省 44%。
# 下界 64 是给魔法幽灵（世界高 ~34）这类极小体型的，再小就没细节了；
# 上界 200 是给巨人（世界高 ~258）×0.75≈193 用的；巨人单条纹理本来就大，
# 再往上加只会吃 RAM 而屏幕上看不出差别（面板只有 544 高）。
DENSITY     = 0.75   # 仅 target_for() 兜底用；v80 主路径见 WORLD_SCALE
TARGET_MIN  = 24
TARGET_MAX  = 512    # v80：巨人按屏幕密度烘焙可达 300+，旧的 200 会截断
# 世界单位 -> 屏幕像素，必须与 native/src/battle/battle_internal.h 的
# WORLD_SCALE 完全一致。烘焙目标按它算，运行时 scale 才恰好等于 1.0。
WORLD_SCALE = 544.0 / 600.0
                    # 原 64px 相对共享图 zombie_walk.png(120px) 像素密度低一档、
                    # 绘制时被放大 1.67 倍显得糊；提到 96px 明显改善清晰度。
                    # 不设 120 是因为会让 vpk 体积与单条纹理内存翻倍，
                    # 96px 是清晰度/体积/RAM 的折中（见 zombie_sprite.h ZS_CACHE）。

# 槽位顺序必须与 native/src/animation/zombie_sprite.h 的 ZS_* 宏完全一致，
# 否则 ZSPR.clip_start[] 会整体错位（运行时按下标取条，错一位就播成别的动作）。
#   v60 新增 RUN / JUMP：撑杆跳僵尸的「助跑 → 撑杆起跳」是两段独立 clip。
#   v61 新增 GASP / ANGER / ANGEREAT：读报僵尸报纸被打掉后的
#        「喘气（Gasp）→ 暴走（AngryWalk / AngryEat）」三段演出。
ZS_WALK, ZS_EAT, ZS_ATTACK, ZS_DEATH, ZS_RUN, ZS_JUMP = 0, 1, 2, 3, 4, 5
ZS_GASP, ZS_ANGER, ZS_ANGEREAT = 6, 7, 8
# v62：断肢后的替换动作。原作僵尸的伤害点（DamagePoint）分两级：
#   "Arm"  50%  -> 外臂图层关掉，之后走路/啃食都是**无臂**身体
#   "Head" 归零 -> 头图层关掉（头作为碎片飞出去），死亡用**无头**尸体
# 所以走路/啃食/死亡各要一条「缺部件」的替换条，只在素材支持时才产出
# （extract 阶段按图层集合成的 __noarm / __nhna 条）。
ZS_WALK_NOARM, ZS_EAT_NOARM, ZS_DEATH_NOARM = 9, 10, 11
NSTATES = 12


def target_for(world_h):
    """按角色世界高度决定烘焙像素高。

    固定 96px 的问题是：巨人站立 258 art px 被压到 96，运行时再放大
    6.5 倍才到屏幕尺寸，等于把 93px 宽的图拉成 600px —— 巨人在游戏里
    看着就是一团糊，用户反馈的「贴图尺寸不对」有相当一部分来自这里。
    """
    if world_h <= 0.0:
        return TARGET
    return int(max(TARGET_MIN, min(TARGET_MAX, round(world_h * DENSITY))))


def read_zombie_defs():
    """返回 [(name, phys, behave), ...]，顺序与 TD_ZOMBIE_DEFS 一致。

    需要 phys（ZOMBIE_PHYSIQUE）是因为「同体型归一化」要用它分组：
    巨人族的 walk 姿势里棒子举得高低不同，stand 包围盒高度能差 50%，
    按各自 bbox 定尺寸会让同一种巨人在不同变体间忽大忽小。

    需要 behave（TD_ZBF_*）是因为 RUN / JUMP 两个槽位只对个别行为开放：
    带 Run/Jump 动画的僵尸有 12 种（雪橇队员、骑鸭、袋鼠、扫地机…），
    但只有撑杆跳（behave & 1）会把它们当作「助跑/撑杆跳」播。
    全收的话每条 Jump 43 帧 × 5MB，凭空给 vpk 多塞 60MB。
    """
    txt = open(TD_ZOMBIE_H, encoding='utf-8', errors='replace').read()
    i = txt.find('TD_ZOMBIE_DEFS')
    if i < 0:
        return []
    seg = txt[i:]
    end = seg.find('\n};')
    if end > 0:
        seg = seg[:end]
    # 只认表格行 `{ "Name", ...` —— 不能裸搜 "Zombie*" 字符串，
    # 否则表格里夹的注释（例如 v56 给 ZombieFlagCone 写的说明）会被
    # 当成一条僵尸名，导致 ZS_COUNT 比 TD_ZOMBIE_DEF_COUNT 多 1，
    # 运行时按下标取 ZSPR 就整体错位。
    out = []
    for m in re.finditer(r'\{\s*"([A-Za-z0-9_]+)"\s*,'
                         r'\s*[-\d.]+f\s*,\s*[-\d.]+f\s*,\s*[-\d.]+f\s*,\s*[-\d.]+f\s*,'
                         r'\s*\d+\s*,\s*\d+\s*,\s*(\d+)\s*,\s*\d+\s*,'
                         r'\s*[-\d.]+f\s*,\s*(\d+)\s*\}', seg):
        out.append((m.group(1), int(m.group(2)), int(m.group(3))))
    return out


def read_zombie_names():
    return [n for n, _, _ in read_zombie_defs()]


def scan_folders():
    out = {}
    if not os.path.isdir(ANIME_OUT):
        return out
    for d in os.listdir(ANIME_OUT):
        mp = os.path.join(ANIME_OUT, d, 'manifest.json')
        if not os.path.isfile(mp):
            continue
        try:
            m = json.load(open(mp, encoding='utf-8'))
        except Exception:
            continue
        if m.get('type') == 'zombie':
            out[d.lower()] = d
    return out


def classify(name, pole=False):
    n = name.lower()
    # 注意顺序：先判 death 再判 eat，因为 'death' 子串里含 'eat'，
    # 否则所有死亡 clip 会被误判成 EAT（d[eat]h）。
    if 'death' in n or n == 'die' or 'waterdeath' in n:
        return ZS_DEATH
    # ---- 撑杆跳专属：助跑（Run）/ 撑杆起跳（Jump）----
    # 原作 TowerDefenseZombiePolevaulter：
    #   Walk()            -> jumpOver? ToWalk : ToRun
    #   RunEntered        -> SetAnimation("Run", loop:true)，timeScale ×3
    #   RunProcessing     -> 前方出现可攻击植物 -> 事件 ToJump
    #   JumpEntered       -> SetAnimation("Jump", loop:false)，timeScale ×2
    # 所以 Walk / Run / Jump 是三个独立 clip，早期只认 walk 类，
    # Run 和 Jump 全被并进 WALK 槽（还只取第一条），撑杆跳僵尸于是
    # 全程只有走路动作，压根没有助跑和跳跃。
    # 只对 behave & TD_ZBF_POLE 的僵尸开放：另有 9 种僵尸也带 Run/Jump
    # （雪橇队员/骑鸭/袋鼠/扫地机），它们的 Jump 不是撑杆跳，
    # 收进来只会白白撑大 vpk。
    if pole:
        if n in ('run', 'angryrun'):
            return ZS_RUN
        if n in ('jump', 'swimjump'):
            return ZS_JUMP
    # ---- 读报僵尸的「暴走」三段（v61）----
    # 原作 TowerDefenseZombiePaper.cs：
    #   ArmorHitpointsEmpty("Paper") -> SendStateEvent("ToGasp")
    #   GaspEntered  -> sprite.SetAnimation("Gasp", loop:false)
    #   AnimeCompleted("Gasp") -> timeScaleInit = 3.0; angry = true; Walk()
    #   ApplyAngryPresentation -> walkAnimeClip = "AngryWalk",
    #                             attackAnimeClip = "AngryEat"
    # 这三条是**替换**走路/啃食的整身动作，不是「走路的一种变体」。
    # 早先把 AngryWalk 当 WALK 变体、AngryEat 当 EAT 变体收进槽里，
    # 于是 zvar（出生时随机 0/1）有一半概率选中「已经暴走、手里没报纸」
    # 的动作 —— 读报僵尸场上看着就是「拿着报纸却播暴走走路」「走路动画没了」。
    if 'gasp' in n:
        return ZS_GASP
    if 'angrywalk' in n or 'walkangry' in n:
        return ZS_ANGER
    if 'angryeat' in n or 'eatangry' in n:
        return ZS_ANGEREAT
    # 砸击 / 投掷：巨人系列的 Smash（轮电线杆砸），以及 Fire（抛小鬼）。
    # 这一态必须在 Eat 之前判 —— 巨人的攻击动作就是 Smash，它**没有** Eat
    # 动画（原作 TowerDefenseZombieGargantuarBase.AttackEntered 直接
    # SetAnimation(attackAnimeClip) 且 loop=true，attackAnimeClip = Smash）。
    # 早期版本只认 walk/eat/death，把 Smash 整条丢掉了，于是巨人砸植物时
    # 没有攻击动画可播，只能退化去播走路。
    if 'smash' in n or n == 'fire':
        return ZS_ATTACK
    if 'eat' in n or n == 'attack':
        return ZS_EAT
    # 移动动画：walk 类、载具 drive 类，以及无 Walk 的僵尸用 Idle 作为移动/站立姿态
    # （女巫/袋鼠/天使等原作就是 SetAnimation("Idle") 循环移动）。
    # 排除子部件 idle（headidle/doomidle/downidle/landidle/gunidle/magicidle）。
    if 'walk' in n or n in ('run', 'moonwalk'):
        return ZS_WALK
    if 'drive' in n:
        return ZS_WALK
    if n == 'idle' or n in ('idle1', 'idle2'):
        return ZS_WALK
    return -1


def measure_stand(folder, mp):
    """量「站立姿态」的**真实像素**包围盒（art px，cell 局部坐标）。

    为什么不能直接用 manifest 里的 stand：那是抽取器按 .res 每个图层
    的**媒体矩形**并集算出来的，而媒体矩形是符号画布、不是可见像素 ——
    Adobe Animate 导出时画布普遍比角色大一圈（有的图层整块 158x166 里
    只有一小块内容）。于是 stand 比真实美术高出 10%~30%、底边还掉到
    画布底：

      · foot_y 取 stand 底边 -> 角色被画在地面之上（读报僵尸浮空 16 世界单位、
        约 13 屏幕像素，看起来就是「整个人飘在草坪上、好像变小了」）；
      · art_h 取 stand 高 -> world_h 跟着虚高（读报僵尸 160.8 vs 真实 138）。

    这里直接从已导出的 PNG 精灵条上量 alpha（>0）包围盒，拿到真实像素。
    逐条最多抽 8 帧（走路循环里角色会左右摆，全条取并集会把「扫过的范围」
    当成角色宽度，水平中心就不准了）。返回 [x0,y0,x1,y1] 或 None。
    """
    if not mp:
        return None
    cw = float(mp.get('cell_w') or 0.0)
    ch = float(mp.get('cell_h') or 0.0)
    if cw <= 0.0 or ch <= 0.0:
        return None
    clips = mp.get('clips') or {}
    # 站立参考 = 常态移动姿态（walk/idle/run/drive），排除死亡（会把身体挪走）、
    # 暴走/喘气（那是「生气之后」的姿势，不能当常态尺寸基准）。
    names = [c for c in clips
             if any(k in c.lower() for k in ('walk', 'idle', 'run', 'drive'))
             and 'death' not in c.lower() and 'die' not in c.lower()
             and 'angry' not in c.lower() and 'gasp' not in c.lower()]
    if not names:
        return None

    x0 = y0 = 1e18
    x1 = y1 = -1e18
    cxs = []
    for cname in names:
        c = clips.get(cname) or {}
        fn = str(c.get('strip') or '').replace('\\', '/').split('/')[-1]
        if not fn:
            continue
        src = os.path.join(ANIME_OUT, folder, fn)
        if not os.path.isfile(src):
            continue
        try:
            im = Image.open(src).convert('RGBA')
        except Exception:
            continue
        alpha = im.split()[-1]
        nf = max(1, int(c.get('frames') or 1))
        # 整条一次性取 alpha 包围盒 -> 上下边就是「所有帧的并集」，精确且快。
        # （早先只抽 8 帧估上下边，会漏掉最低的那一帧，脚底反而陷进地面 2~6 单位。）
        whole = alpha.getbbox()
        if whole:
            y0 = min(y0, float(whole[1])); y1 = max(y1, float(whole[3]))
        # 水平中心必须逐帧算：走路时手臂前后摆，整条并集的中点会被摆幅拉偏。
        step = max(1, nf // 8)
        for i in range(0, nf, step):
            bx = alpha.crop((int(i * cw), 0, int((i + 1) * cw), int(ch))).getbbox()
            if not bx:
                continue
            x0 = min(x0, float(bx[0])); x1 = max(x1, float(bx[2]))
            cxs.append((bx[0] + bx[2]) * 0.5)
    if x0 >= 1e17 or not cxs:
        return None
    # 水平中心取各帧中心的均值（不是并集中点）：走路时手臂前后摆，
    # 并集中点会被摆幅拉偏。
    cx = sum(cxs) / float(len(cxs))
    half = max(1.0, (x1 - x0) * 0.5)
    return [round(cx - half, 2), round(y0, 2), round(cx + half, 2), round(y1, 2)]


def bake_clip(folder, cname, clip, mp=None, fw=None, target=None):
    """把一条精灵条逐帧重采样到 (fw x target) 并落盘。

    **必须逐帧重采样、且整条宽度 = fw * frames**：早期版本是把整条
    `resize(round(ow*TARGET/oh), TARGET)`，宽度通常不是帧数的整数倍，
    运行时又按 `frame * (tex_w/frames)` 取样，误差逐帧累积 ——
    39 帧的死亡动画到最后一帧能偏 13px（12% 个 cell），看起来就是
    「僵尸被动画框切成两半、左边缘露出上一帧的残片」。
    """
    if target is None:
        target = TARGET
    strip = clip.get('strip', '')
    fname = strip.replace('\\', '/').split('/')[-1]
    if not fname:
        return None
    src = os.path.join(ANIME_OUT, folder, fname)
    if not os.path.isfile(src):
        return None
    from PIL import Image
    im = Image.open(src).convert('RGBA')
    ow, oh = im.size
    if oh <= 0:
        return None
    frames = int(clip.get('frames', 1)) or 1
    if fw is None:
        fw = max(1, int(round((ow / frames) * target / oh)))
    im2 = resize_strip(im, frames, fw, target)
    # 手工变体目录不写正式源：只跳过落盘，索引数据结构仍照常生成
    if asset_write_allowed(folder):
        od = os.path.join(OUT_ASSETS, folder)
        os.makedirs(od, exist_ok=True)
        dst = os.path.join(od, fname)
        im2.save(dst)
        bake_armor(folder, cname, mp, fw, target)
    fps = clip.get('fps', 12.0)
    try:
        fps = float(fps)
    except Exception:
        fps = 12.0
    if fps <= 0.0:
        fps = 12.0
    loop = 1 if clip.get('loop') else 0
    # 载具行驶动画（Drive）原作里是循环移动动画（GetRidingClip()=="Drive"），
    # 但 manifest 里 loop 标成 false，这里强制循环，否则僵尸只播一帧就定格。
    if 'drive' in fname.lower():
        loop = 1
    # 砸击（Smash）同理，甚至更要紧：原作
    #   TowerDefenseZombieGargantuarBase.AttackEntered:
    #     sprite.SetAnimation(attackAnimeClip, loop: true, 0.2)
    # 攻击状态一直循环播 Smash，直到目标植物被砸掉。
    # manifest 里 loop=false，不强制的话运行时播一遍就定格在最后一帧
    # （举着棒子不动），看起来就是「攻击动画不对」。
    # Fire（抛小鬼）例外——它是由 Fire 状态单次触发的，播完回 Walk。
    if 'smash' in fname.lower():
        loop = 1
    # 助跑（Run / SwimRun / DolphinRun / AngryRun）原作全部是
    #   SetAnimation("Run", loop: true, 0.2)
    # manifest 里同样标成 false，不强制循环的话撑杆跳僵尸助跑一步就定格。
    if 'run' in fname.lower():
        loop = 1
    # 帧事件：原作 AdobeAnimateUI.AnimeEvent 在指定帧回调角色脚本
    # （巨人 Smash 第 21 帧的 "smash" -> GargantuarSmashComponent.SmashAttack）。
    # 伤害就是被这个事件打出去的，不是按固定秒数轮询。
    #
    # 撑杆跳的 Jump clip 用法不同：它的 "check" 事件（第 21 帧）是
    #   TowerDefenseZombiePolevaulter.AnimeEvent:
    #     case "check": isJump = true;      // 从这个事件起才检测高个植物
    # 运行时靠它决定「什么时候开始可能被坚果拦下」，所以同样要导出。
    ev = -1
    want = ('smash', 'fire')
    if 'jump' in fname.lower():
        want = ('check',)
    for e in (clip.get('events') or []):
        cmd = str(e.get('command') or '').lower()
        if cmd in want:
            try:
                ev = int(e.get('rel'))
            except Exception:
                ev = -1
            break
    return {'file': 'zombies/%s/%s' % (folder, fname),
            'frames': int(clip.get('frames', 1)),
            'loop': loop,
            'fps': fps,
            'event': ev}


def resize_strip(im, frames, fw, fh):
    """按帧切开分别缩放，拼成宽 = fw*frames 的条（帧宽严格整除）。"""
    from PIL import Image
    ow, oh = im.size
    f0 = ow / float(frames)
    out = Image.new('RGBA', (fw * frames, fh), (0, 0, 0, 0))
    for i in range(frames):
        x0 = int(round(i * f0)); x1 = int(round((i + 1) * f0))
        x1 = max(x0 + 1, min(x1, ow))
        f = im.crop((x0, 0, x1, oh))
        if f.size != (fw, fh):
            f = f.resize((fw, fh), Image.LANCZOS)
        out.paste(f, (i * fw, 0))
    return out


def bake_armor(folder, cname, mp, fw, target=None):
    """把某 clip 的护甲装饰层条按同样的缩放落盘。

    护甲条与 body 条共用同一个 cell 和帧数，缩放后仍逐像素对齐，
    运行时按同帧号叠加即可（见 zombie_sprite.c）。
    """
    if not mp or not asset_write_allowed(folder):
        return
    if target is None:
        target = TARGET
    arms = mp.get('armor_strips') or {}
    od = os.path.join(OUT_ASSETS, folder)
    for kind, clips in arms.items():
        info = clips.get(cname)
        if not info:
            continue
        fname = (info.get('strip') or '').replace('\\', '/').split('/')[-1]
        if not fname:
            continue
        src = os.path.join(ANIME_OUT, folder, fname)
        if not os.path.isfile(src):
            continue
        im = Image.open(src).convert('RGBA')
        nf = int(info.get('frames') or 0)
        if nf <= 0:
            continue
        resize_strip(im, nf, fw, target).save(os.path.join(od, fname))


# 死亡 clip 优先级（越小越优先）。同一种僵尸常有多种死亡动画，
# 全部烘焙会让 vpk 体积明显膨胀，所以只保留最优先的 2 条。
#   Death         通用倒地（105 种僵尸用它）
#   Death1/Death2 变体
#   DeathAngry    读报僵尸狂暴后的死亡
#   DeathNoPaper  报纸被打掉后的死亡
#   Superlongdeath 超长版（137 帧 = 11.4s，运行时会被快放压缩）
#   SwimDeath/Waterdeath/DolphinDeath/AquariumDeath 水面死亡，排最后
_DEATH_PRIORITY = ('death', 'death1', 'deathangry', 'deathnopaper',
                   'death2', 'deathdeal', 'die', 'superlongdeath')
_MAX_DEATH_CLIPS = 2


def death_priority(name):
    n = name.lower()
    for i, key in enumerate(_DEATH_PRIORITY):
        if n == key:
            return i
    return len(_DEATH_PRIORITY) + 1


# 同一僵尸的「灰化 / 载具」变体在原版里是独立 .res，但视觉上就是本体 + 外观差异，
# 直接复用本体精灵条即可。仅当本体没有精确同名文件夹时才回退到这些安全后缀。
_SAFE_SUFFIX = ('Ash', 'Vehicle')


def find_folder(name, folders, recipe=None):
    if name.lower() in folders:
        return folders[name.lower()]
    # 变体僵尸：护甲变体用基础僵尸的目录（护甲靠运行时叠加），
    # 换色变体直接复用本体目录；植物头变体在 compose 阶段已生成同名目录。
    if recipe:
        f = recipe.get('folder')
        if f and os.path.isdir(os.path.join(ANIME_OUT, f)):
            return f
    for suf in _SAFE_SUFFIX:
        if (name + suf).lower() in folders:
            return folders[(name + suf).lower()]
    return None


def main():
    import argparse
    global ANIME_OUT, OUT_ASSETS, DATA_H, RECIPES, TD_ZOMBIE_H
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--source', default=ANIME_OUT)
    ap.add_argument('--assets-out', default=OUT_ASSETS)
    ap.add_argument('--data-header', default=DATA_H)
    ap.add_argument('--catalog-header', default=str(ROOT / 'native/src/animation/zombie_clip_catalog.h'))
    ap.add_argument('--recipes', default=RECIPES)
    ap.add_argument('--definitions', default=TD_ZOMBIE_H)
    ap.add_argument('--allow-index-rebuild', action='store_true',
                    help='允许把重建后的索引头写回正式源（会先备份；之后必须 restore --apply）')
    args = ap.parse_args()
    ANIME_OUT, OUT_ASSETS, DATA_H = args.source, args.assets_out, args.data_header
    RECIPES, TD_ZOMBIE_H = args.recipes, args.definitions
    check_index_guard(args)
    from PIL import Image
    defs = read_zombie_defs()
    names = [n for n, _, _ in defs]
    phys = {n: p for n, p, _ in defs}
    behave = {n: b for n, _, b in defs}
    folders = scan_folders()
    recipes = {}
    if os.path.isfile(RECIPES):
        try:
            recipes = json.load(open(RECIPES, encoding='utf-8'))
        except Exception:
            recipes = {}
    print('[bake] %d zombie defs, %d extracted folders, %d recipes'
          % (len(names), len(folders), len(recipes)))

    # ---- 第一遍：解析每种僵尸的 manifest 与站立度量 ----
    # 必须先扫一遍再烘焙，才能做「同体型归一化」和「stand 继承」（见下）。
    raw = {}
    for name in names:
        rec = recipes.get(name) or {}
        armor = (rec.get('armor') or '') if rec.get('kind') == 'armor' else ''
        folder = find_folder(name, folders, rec)
        if not folder:
            raw[name] = None
            continue
        mp = json.load(open(os.path.join(ANIME_OUT, folder, 'manifest.json'), encoding='utf-8'))
        raw[name] = dict(folder=folder, mp=mp, armor=armor)

    # stand 继承：植物头变体（ZombieGargantuarGloompult 这类）是
    # 「基础僵尸无头身体 + 植物头」二次合成的产物，合成脚本会重写 manifest。
    # 一旦漏写 stand，烘焙就拿不到脚底线，运行时会退回按 physique 硬给高度 ——
    # 结果就是巨人被画成普通僵尸大小、脚还浮空。
    # 这里兜底：清单里没有 stand 就向 decor.base 借（两者 cell 尺寸相同）。
    def stand_of(name, seen=None):
        d = raw.get(name)
        if not d:
            return None
        s = d['mp'].get('stand')
        if s:
            return s
        base = (d['mp'].get('decor') or {}).get('base')
        if base and base != name:
            seen = seen or set()
            if name in seen:
                return None
            seen.add(name)
            b = raw.get(base)
            if b and (abs(b['mp'].get('cell_w', 0) - d['mp'].get('cell_w', 0)) < 1.0
                      and abs(b['mp'].get('cell_h', 0) - d['mp'].get('cell_h', 0)) < 1.0):
                return b['mp'].get('stand') or stand_of(base, seen)
        return None

    info = {}
    for name in names:
        d = raw.get(name)
        if not d:
            info[name] = None
            continue
        mp = d['mp']
        cw = float(mp.get('cell_w', 1)) or 1.0
        ch = float(mp.get('cell_h', 1)) or 1.0
        stand = stand_of(name)
        raw_h = 0.0
        if stand and len(stand) == 4:
            raw_h = max(1.0, float(stand[3]) - float(stand[1]))
        # 优先用「按像素量出来的」站立包围盒（见 measure_stand 的说明）：
        # manifest 的 stand 来自图层媒体矩形，普遍比真实美术大 10%~30%，
        # 直接拿它当脚底线会让角色浮空、当高度会让 world_h 虚高。
        meas = measure_stand(d['folder'], mp)
        if meas:
            stand = meas
        art_h = 0.0
        if stand and len(stand) == 4:
            art_h = max(1.0, float(stand[3]) - float(stand[1]))
        info[name] = dict(folder=d['folder'], mp=mp, cw=cw, ch=ch,
                          stand=stand, art_h=art_h, armor=d['armor'],
                          phys=phys.get(name, 0), meas=bool(meas),
                          stand_raw_h=raw_h,
                          pole=bool(behave.get(name, 0) & 1))

    # ---- 同体型归一化：HUGE（phys=4）统一世界高度 ----
    # 巨人族的 walk 姿势差别很大（有的把电线杆举过头顶、有的扛在肩上），
    # 实测站立像素高 182~232 差出 27%。按各自 bbox 定尺寸的后果就是
    # 「同一关里两只巨人一大一小」。
    # 基准取标准巨人 ZombieGargantuar 的站立高（它是原型，数值最干净）；
    # 取全组中位数会被一堆「没把棒子举起来」的变体拉低。
    # 注意：world_h 统一之后，每只巨人的 ref_h 仍取**自己**的实测高，
    # 所以放大/缩小的比例各自不同，最终屏幕上都是同一个高度（这是 v57
    # 「同族一样大」的本意，只是当时的基准值是虚高的 stand 高度）。
    huge = {}
    for n, v in info.items():
        if v and v['art_h'] > 0 and v['phys'] == 4:
            huge[n] = v['art_h']
    huge_world = 0.0
    if huge:
        ref = huge.get('ZombieGargantuar')
        if not ref:
            vals = sorted(huge.values())
            ref = vals[len(vals) // 2]
        huge_world = ref * ART2WORLD
        print('[bake] HUGE group: %d kinds, art_h %s -> world_h %.1f'
              % (len(huge), ('%.1f (ZombieGargantuar)' % ref)
                 if 'ZombieGargantuar' in huge else 'median %.1f' % ref, huge_world))

    zsc = []          # list of {file, frames, loop, fps, event}
    # (folder, cw, ch, world_h, ref_h, foot_y, ref_cx, starts[4], counts[4], armor)
    zspr = []
    matched = 0

    for name in names:
        d = info.get(name)
        if not d:
            zspr.append((None, 0, 0, 0.0, 0.0, 0.0, 0.0,
                         [0] * NSTATES, [0] * NSTATES, '',
                         [-1.0, -1.0, 0.0, 0.0, -1.0, -1.0, 0.0, 0.0]))
            continue
        folder, mp, cw, ch, stand, art_h, armor = (
            d['folder'], d['mp'], d['cw'], d['ch'], d['stand'], d['art_h'], d['armor'])

        if art_h > 0.0:
            world_h = art_h * ART2WORLD
            if phys.get(name, 0) == 4 and huge_world > 0.0:
                world_h = huge_world
        else:
            world_h = 0.0

        # v80：烘焙像素密度 = 屏幕显示密度，让运行时 scale 恒为 1.0。
        #
        # 运行时 zombie_render_height() 给的是 h = world_h * WORLD_SCALE；
        # 本脚本写进 ZSPR 的 ref_h = art_h * target / ch（ch = 原始 cell 高）。
        # draw_zombie_sprite() 用 scale = h / ref_h，所以要让 scale == 1，
        # 必须 target = ch * world_h * WORLD_SCALE / art_h。
        #
        # 旧的 DENSITY=0.75 + TARGET_MAX=200 让大多数僵尸被放大 1.2~1.7 倍
        # （ZombieZamboni 甚至 1.71x），这是「全场发虚」的主因之一。
        # 巨人族 world_h 被归一化成 huge_world，公式仍然成立：按各自 art_h
        # 反推 target，既保持屏幕上同族一样高，又不会互相放大倍数不同。
        if art_h > 0.0 and world_h > 0.0:
            target = int(round(ch * world_h * WORLD_SCALE / art_h))
            target = int(max(TARGET_MIN, min(TARGET_MAX, target)))
        else:
            target = target_for(max(world_h, d.get('stand_raw_h') or 0.0))
        fw = max(1, int(round(cw * target / ch)))

        if stand and len(stand) == 4:
            sy = target / ch
            ref_h = max(1.0, art_h * sy)
            foot_y = float(stand[3]) * sy
            ref_cx = (float(stand[0]) + float(stand[2])) * 0.5 * (fw / cw)
        else:
            ref_h, foot_y, ref_cx = float(target), float(target), fw * 0.5

        clips = mp.get('clips', {})
        bystate = [[] for _ in range(NSTATES)]
        for cname, c in clips.items():
            st = classify(cname, pole=d['pole'])
            if st < 0:
                continue
            bystate[st].append((cname, c))

        starts = [0] * NSTATES
        counts = [0] * NSTATES

        # WALK：优先 walk/drive 类；没有才退回 idle 类
        # （女巫/袋鼠/天使等原作就是 SetAnimation("Idle") 循环移动）。
        walk_clips = bystate[ZS_WALK]
        walk_only = [cc for cc in walk_clips
                     if 'idle' not in cc[0].lower() and 'wheelie' not in cc[0].lower()]
        if walk_only:
            walk_clips = walk_only
        else:
            walk_clips = [cc for cc in walk_clips
                          if cc[0].lower() in ('idle', 'idle1', 'idle2')]
        # EAT 直接全收；ATTACK 只收 **Smash**（巨人的砸击动作），
        # 不能把 Fire 收进来 —— Fire 是「抛小鬼」的一次性演出
        # （TowerDefenseZombieGargantuarBase.Fire() -> Fire 状态 -> Walk），
        # 拿来当攻击动画会让巨人对着植物做扔东西的动作。
        atk_clips = sorted([cc for cc in bystate[ZS_ATTACK]
                            if 'smash' in cc[0].lower()],
                           key=lambda cc: cc[0])
        # RUN / JUMP 各只收第一条：撑杆跳僵尸只有一套助跑、一套撑杆跳。
        # 排序键把旱地版排在水里版前面（Jump 优先于 SwimJump，Run 优先于 SwimRun），
        # 否则会跟着 manifest 的键顺序随机，某次烘焙抽到泳装条就变成
        # 「陆地上撑杆跳却在踩水」。
        run_clips = sorted(bystate[ZS_RUN], key=lambda cc: (0 if cc[0].lower() == 'run' else 1, cc[0]))[:1]
        jump_clips = sorted(bystate[ZS_JUMP], key=lambda cc: (0 if cc[0].lower() == 'jump' else 1, cc[0]))[:1]
        # 读报三段（v61）：各只收第一条。Gasp 是 13 帧的单次演出，
        # AngryWalk / AngryEat 是暴走后的**替换**动作（整身），
        # 不能再留在 WALK/EAT 槽里让 zvar 随机播。
        gasp_clips = sorted(bystate[ZS_GASP], key=lambda cc: cc[0])[:1]
        anger_clips = sorted(bystate[ZS_ANGER],
                             key=lambda cc: (0 if cc[0].lower() == 'angrywalk' else 1,
                                             cc[0]))[:1]
        angereat_clips = sorted(bystate[ZS_ANGEREAT],
                                key=lambda cc: (0 if cc[0].lower() == 'angryeat' else 1,
                                                cc[0]))[:1]
        # ---- v62：断肢后的替换条 ----
        # __noarm 条与同名 body clip 帧数完全一致（extract 阶段按图层关+换断口图
        # 重新合成），所以整条替换即可，运行时按 arm_off 换槽。
        _noarm = mp.get('noarm_strips') or {}

        def _nv(cname, base):
            c = _noarm.get(cname)
            if not c:
                return None
            d = dict(c)
            d['loop'] = (base.get('loop', True) if base else True)
            d['fps'] = (base.get('fps', 12.0) if base else 12.0)
            return d

        walk_noarm = [(cn, _nv(cn, c)) for cn, c in walk_clips]
        walk_noarm = [(cn, v) for cn, v in walk_noarm if v]
        eat_noarm = [(cn, _nv(cn, c)) for cn, c in bystate[ZS_EAT]]
        eat_noarm = [(cn, v) for cn, v in eat_noarm if v]

        plan = ((ZS_WALK, walk_clips), (ZS_EAT, bystate[ZS_EAT]),
                (ZS_ATTACK, atk_clips[:2]),
                (ZS_RUN, run_clips), (ZS_JUMP, jump_clips),
                (ZS_GASP, gasp_clips), (ZS_ANGER, anger_clips),
                (ZS_ANGEREAT, angereat_clips),
                (ZS_WALK_NOARM, walk_noarm), (ZS_EAT_NOARM, eat_noarm))
        for st, lst in plan:
            for cname, c in lst:
                rec = bake_clip(folder, cname, c, mp, fw, target)
                if not rec:
                    continue
                if counts[st] == 0:
                    starts[st] = len(zsc)
                zsc.append(rec)
                counts[st] += 1
        # DEATH：按优先级排序后取前 N 条
        death_sorted = sorted(bystate[ZS_DEATH],
                              key=lambda cc: (death_priority(cc[0]), cc[0]))
        for cname, c in death_sorted[:_MAX_DEATH_CLIPS]:
            rec = bake_clip(folder, cname, c, mp, fw, target)
            if not rec:
                continue
            if counts[ZS_DEATH] == 0:
                starts[ZS_DEATH] = len(zsc)
            zsc.append(rec)
            counts[ZS_DEATH] += 1
        # 无臂尸体：胳膊在 50% 血就掉了，死亡动画不能在倒地时又长出手来。
        for cname, c in death_sorted[:_MAX_DEATH_CLIPS]:
            d = _nv(cname, c)
            if not d:
                continue
            d['loop'] = 0
            rec = bake_clip(folder, cname, d, mp, fw, target)
            if not rec:
                continue
            if counts[ZS_DEATH_NOARM] == 0:
                starts[ZS_DEATH_NOARM] = len(zsc)
            zsc.append(rec)
            counts[ZS_DEATH_NOARM] += 1

        # ---- v62：肢体碎片（头 / 胳膊）----
        # 由 extract 阶段从「完整帧 - 缺部件帧」差分得到，形状完全来自原素材。
        # 这里按同一缩放系数落到 assets，运行时直接贴图 + 旋转。
        _box = [-1.0, -1.0, 0.0, 0.0, -1.0, -1.0, 0.0, 0.0]
        _s = target / float(ch) if ch > 0 else 1.0
        for _i, _k in ((0, 'head_png'), (4, 'arm_png')):
            d = mp.get(_k)
            if not d:
                continue
            src = os.path.join(ANIME_OUT, folder,
                               os.path.basename(d['png'].replace('\\', '/')))
            if not os.path.isfile(src):
                continue
            im = Image.open(src).convert('RGBA')
            nw = max(1, int(round(im.size[0] * _s)))
            nh = max(1, int(round(im.size[1] * _s)))
            if asset_write_allowed(folder):
                od = os.path.join(OUT_ASSETS, folder)
                os.makedirs(od, exist_ok=True)
                im.resize((nw, nh), Image.LANCZOS).save(
                    os.path.join(od, '%s__%s.png' % (folder, _k.split('_')[0])))
            b = d['bbox']
            _box[_i] = b[0] * _s
            _box[_i + 1] = b[1] * _s
            _box[_i + 2] = (b[2] - b[0]) * _s
            _box[_i + 3] = (b[3] - b[1]) * _s

        zspr.append((folder, cw, ch, world_h, ref_h, foot_y, ref_cx,
                     starts, counts, armor, _box))
        if counts[0] > 0:
            matched += 1
        print('  %-30s px=%-3d walk=%d eat=%d atk=%d death=%d run=%d jump=%d'
              ' gasp=%d angry=%d/%d  art=%.0f world_h=%.0f'
              % (name, target, counts[0], counts[1], counts[2], counts[3],
                 counts[4], counts[5], counts[6], counts[7], counts[8],
                 art_h, world_h))

    # 写出数据头（CRLF 以符合工程约定）
    L = []
    L.append('/* AUTO-GENERATED by bake_zombie_sprites.py -- do not edit */')
    L.append('#ifndef ZOMBIE_SPRITES_DATA_H')
    L.append('#define ZOMBIE_SPRITES_DATA_H')
    L.append('')
    L.append('#define ZS_COUNT %d' % len(zspr))
    L.append('')
    L.append('static const struct ZSClip ZSCLIP[] = {')
    for r in zsc:
        L.append('  { "%s", %d, %d, %.1f, %d },'
                 % (r['file'], r['frames'], r['loop'], r['fps'], r['event']))
    L.append('};')
    L.append('')
    L.append('static const struct ZSpr ZSPR[ZS_COUNT] = {')
    for (folder, cw, ch, world_h, ref_h, foot_y, ref_cx, starts, counts, armor,
         box) in zspr:
        if folder is None:
            L.append('  { NULL, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,'
                     ' {%s}, {%s}, "", {%s} },'
                     % (','.join(['0'] * NSTATES), ','.join(['0'] * NSTATES),
                        ','.join(['-1.0f'] * 8)))
        else:
            # struct ZSpr: (cell_w, cell_h, world_h, ref_h, foot_y, ref_cx)
            # + 两组各 NSTATES 个 int（WALK/EAT/ATTACK/DEATH/RUN/JUMP）+ armor 后缀
            # + part[8]（头 box / 胳膊 box，烘焙像素，cell 局部）。
            # 用 NSTATES 拼字符串而不是手写 6 个数字：v60 加态时手写漏改
            # 会让整张表错位（C 的聚合初始化缺项会被补 0，多一项则编译报错，
            # 两种都很难一眼看出）。
            L.append('  { "%s", %.1f, %.1f, %.1f, %.1f, %.1f, %.1f,'
                     ' {%s}, {%s}, "%s", {%s} },'
                     % (folder, cw, ch, world_h, ref_h, foot_y, ref_cx,
                        ','.join(str(x) for x in starts),
                        ','.join(str(x) for x in counts),
                        armor or '',
                        ','.join('%.1ff' % v for v in box)))
    L.append('};')
    L.append('')
    L.append('#endif')
    os.makedirs(os.path.dirname(DATA_H), exist_ok=True)
    open(DATA_H, 'w', encoding='utf-8', newline='\r\n').write('\r\n'.join(L))

    from pvztool.animation.gen_zombie_clip_catalog import generate
    generate(zsc, source=ANIME_OUT, out=args.catalog_header)

    # 确保资源目录非空（vita.cmake DIRECTORY 需要至少一个文件）
    os.makedirs(OUT_ASSETS, exist_ok=True)
    keep = os.path.join(OUT_ASSETS, '_.keep')
    if not os.path.exists(keep):
        open(keep, 'w').write('generated by bake_zombie_sprites.py\n')

    print('[bake] done: %d/%d zombies have own sprites, %d strips written'
          % (matched, len(zspr), len(zsc)))
    print('[bake] data header -> %s' % DATA_H)
    if GUARD['skipped']:
        print('[bake] 手工层保护：跳过 %d 个冻结目录的贴图写入（例：%s）'
              % (len(GUARD['skipped']), ', '.join(sorted(GUARD['skipped'])[:4])))


if __name__ == '__main__':
    main()
