#!/usr/bin/env python3
"""Build the external PSV animation data pack without modifying source assets."""
from pathlib import Path
import shutil
import tempfile
import os
import re
import sys
import argparse
from PIL import Image

# 僵王（ZombieBoss）倒地条是 1891x1247 x 上百帧，单张一亿像素以上；这是本工程
# 自己烘的素材，不是恶意图片，关掉 PIL 的「解压炸弹」上限。
Image.MAX_IMAGE_PIXELS = None

root = Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--zombies-dir', type=Path, default=root / 'native/assets/game/zombies')
parser.add_argument('--output-dir', type=Path, default=root / 'vpk')
parser.add_argument('--plants-dir', type=Path, default=root / 'native/assets/game/plants_anim',
                    help='Pre-paged plant animations (included by default in a complete data pack)')
parser.add_argument('--audio-dir', type=Path, default=root / 'native/assets/game/audio',
                    help='离线转码后的 MP3 音频目录（缺失时仅警告，不阻断打包）')
parser.add_argument('--app-assets-manifest', type=Path, help='CMake external_assets.tsv: all formerly embedded game assets')
args = parser.parse_args()
dest = args.output_dir
dest.mkdir(exist_ok=True)
output = dest / 'PVZH'
staging = Path(tempfile.mkdtemp(prefix='pvzh-data-', dir=dest))
temporary = staging / 'PVZH'
temporary.mkdir()
# 以前每次「换包失败」都会在 vpk/ 留一个 1GB 级的 pvzh-data-XXXX 残骸，
# 攒到 14 个就是十几 G。这里只提示、不自动删（可能有别的进程正在打包）。
_stale = sorted(p.name for p in dest.glob('pvzh-data-*') if p != staging)
if _stale:
    print(f'NOTE: {dest} 下还有 {len(_stale)} 个历史 staging 目录，'
          f'可手动删除以释放空间：{", ".join(_stale[:4])}'
          f'{" ..." if len(_stale) > 4 else ""}', flush=True)
# v87 导出的「每个僵尸各自的脑袋」（死亡掉头用的碎片图）。CMake 的 VPK 侧
# 早就 glob 了 assets-src/zombie_heads/*.png，但这条 package_data 通路一直没带上，
# 于是走数据包安装的设备上 zombie_heads/ 整个目录不存在 —— 头碎片抛出去后
# 找不到贴图，表现为「除普通僵尸外，其它僵尸死亡不掉脑袋」。
_zheads_run = root / 'native/assets/game/zombie_heads'
_zheads_src = root / 'assets-src/zombie_heads'
zombie_heads_dir = _zheads_run if _zheads_run.is_dir() else _zheads_src
if not zombie_heads_dir.is_dir():
    sys.exit(f'Missing zombie head fragments: {zombie_heads_dir}'
             '（先跑 tools/extract_zombie_heads.py）')
groups = [
    (root / 'native/assets/game/menu', 'PVZH/assets/game/menu', '*_sunflower.png'),
    (root / 'native/assets/game/npc/dave', 'PVZH/assets/game/npc/dave', '*__part*.png'),
    (root / 'native/assets/game/npc/dave', 'PVZH/assets/game/npc/dave', '*Bubble*.png'),
    (root / 'native/assets/game/npc/dave', 'PVZH/assets/game/npc/dave', '*Fallback.png'),
    (root / 'native/assets/game/npc/dave', 'PVZH/assets/game/npc/dave', 'DaveWallnut.png'),
    (root / 'native/assets/game/settings', 'PVZH/assets/game/settings', '*.png'),
    (root / 'native/assets/game/achievements', 'PVZH/assets/game/achievements', '*.png'),
    (args.zombies_dir, 'PVZH/assets/game/zombies', '*.png'),
    # Runtime animation paths resolve to this tree in all data builds.
    (zombie_heads_dir, 'PVZH/assets/game/zombie_heads', '*.png'),
    (root / 'native/assets/game/effects', 'PVZH/assets/game/effects', '*.png'),
    (root / 'native/generated/animate', 'PVZH/generated/animate', '*.anim'),
    (root / 'native/generated/animate/atlas', 'PVZH/generated/animate/atlas', 'page-*.png'),
]
# v135：模仿者灰层统一改为运行时降饱和（src/rendering/sprite_desaturate.c）。
# pick_gray/（2 张）与 plants_anim_gray/（433 页，约 11 MB）的预烘焙副本
# 不再进包；磁盘目录保留作回归对照样本，但打包清单里不再有这两组。
if args.plants_dir is not None:
    groups.append((args.plants_dir, 'PVZH/assets/game/plants_anim', '*.png'))
# 音频是后加的可选组：还没接线时不该阻断别人的构建，缺失只警告。
if args.audio_dir.is_dir():
    groups.append((args.audio_dir, 'PVZH/assets/game/audio', '*.mp3'))
    # 常驻音效 PCM（tools/gen_sfx_pcm.py 的产物）。缺失只警告，不阻断构建。
    pcm_dir = args.audio_dir / 'sfx_pcm'
    if pcm_dir.is_dir():
        groups.append((pcm_dir, 'PVZH/assets/game/audio/sfx_pcm', '*.pcm'))
    else:
        print(f'WARN: 音效 PCM 目录缺失，本次打包含 mp3 但无常驻音效：{pcm_dir}')
else:
    print(f'WARN: 音频目录缺失，本次打包不含音频：{args.audio_dir}')
files = []
for source, prefix, pattern in groups:
    found = sorted(source.rglob(pattern))
    if not found:
        sys.exit(f'Missing required resource group: {source} ({pattern})')
    files.extend((path, f'{prefix}/{path.relative_to(source).as_posix()}') for path in found)
if args.app_assets_manifest is not None:
    for line in args.app_assets_manifest.read_text(encoding='utf-8').splitlines():
        source, target = line.split('\t', 1)
        source = Path(source)
        if not target.startswith('assets/') or '..' in Path(target).parts or not source.is_file():
            sys.exit(f'Invalid external asset manifest entry: {line}')
        files.append((source, 'PVZH/' + target))
    # The CMake manifest is authoritative when an asset also appears in a group.
    files = list({target: (source, target) for source, target in files}.values())
catalog = (root / 'native/src/animation/zombie_sprites_data.h').read_text(encoding='utf-8')
catalog += (root / 'native/src/animation/zombie_disco_extra.h').read_text(encoding='utf-8')
catalog += (root / 'native/src/animation/zombie_digger_extra.h').read_text(encoding='utf-8')
# v150：气球僵尸的飞行 / 破裂条不在这三张表里，单独并进来 —— 否则
# package_data 会把这些 PNG 当普通图片原样拷贝，而运行时按 4 帧一页取
# <stem>__partNNN.png，一页都找不到，气球僵尸会整只消失。
catalog += (root / 'native/src/animation/zombie_balloon_clips.h').read_text(encoding='utf-8')
# v152：小鬼被巨人抛出时的 Fly / Land 两条（同样不在 ZSPR 的 12 个槽里）。
# 运行时的抛掷行为还没接，但素材要先烘进包里 —— 现在不登记的话，这两条
# 会被当普通图片原样拷贝，将来接行为时按 __partNNN 取页会一页都找不到。
catalog += (root / 'native/src/animation/zombie_imp_clips.h').read_text(encoding='utf-8')
# v152：巨人投掷（Fire）四条 —— 基础巨人 + 三个植物头变体。名字叫 Fire 是因为
# 它含 `fire` 事件（第 25 帧抛小鬼），不是着火；同样不在 ZSPR 的 12 个槽里。
catalog += (root / 'native/src/animation/zombie_garg_throw_clips.h').read_text(encoding='utf-8')
# v152：蹦极系四只的 Drop/Grab/Hold/Raise（ZSPR 里只有一个 Idle 槽）。
catalog += (root / 'native/src/animation/zombie_bungi_clips.h').read_text(encoding='utf-8')
# v193h：海豚系的入水/滑行/跃起/上浮四条也必须拆页，否则运行时按
# <stem>__partNNN 取页会一页都找不到。
catalog += (root / 'native/src/animation/zombie_dolphin_clips.h').read_text(encoding='utf-8')
# v199：爆炸致死 ashScene 的 6 套一次性灰烬帧条（effects/ash/）。
# 它们不在 ZSPR 的 12 个槽里，但运行时同样走 png_sprite_page() 按
# <stem>__partNNN.png 取页；不登记就会原样拷一整条（最宽 11394px），
# 分页缓存 miss 后回退整条又超过 GPU 纹理上限，动画一帧都出不来。
catalog += (root / 'native/src/animation/zombie_ash_clips.h').read_text(encoding='utf-8')
# v323：白天鹅升空 Fly 条（显示专用状态 ZS_SWAN_FLY，同样不在 ZSPR 的 12 个槽里）。
# 不登记的话会被当普通图片原样拷贝成一整条 4712px —— 超过 PSV 的 4096 纹理上限，
# 分页缓存 miss 后回退整条也贴不出来。
catalog += (root / 'native/src/animation/zombie_swan_clips.h').read_text(encoding='utf-8')
catalog += (root / 'native/src/animation/zombie_vehicle_clips.h').read_text(encoding='utf-8')
# Necromancer cast clips use a shared frame-count macro, unlike numeric ZSCLIP rows.
necro = (root / 'native/src/animation/zombie_necro_clips.h').read_text(encoding='utf-8')
necro_defs = (root / 'native/src/animation/zombie_sprite.h').read_text(encoding='utf-8')
necro_frames = re.search(r'^#define\s+NECRO_SPAWN_FRAMES\s+(\d+)', necro_defs, re.M)
if not necro_frames:
    sys.exit('Missing NECRO_SPAWN_FRAMES definition')
catalog += necro.replace('NECRO_SPAWN_FRAMES', necro_frames.group(1))
# v324c：植物头僵尸（僵尸三线豌豆射手 ZombieNormalThreePeater）的待机/开火条。
# 两条都是显示专用状态（ZS_PEA_IDLE / ZS_PEA_ATTACK），不在 ZSPR 的 12 个槽里。
# 不登记会被当普通图片原样拷成一整条（Idle1 宽 5771px，超过 PSV 的 4096 上限），
# 而运行时按 <stem>__partNNN.png 取页 —— 一页都找不到就是「三个头不动」。
# 开火帧数用宏表达，与 NECRO_SPAWN_FRAMES 同一处理方式。
_pea = (root / 'native/src/animation/zombie_pea_clips.h').read_text(encoding='utf-8')
_pea_frames = re.search(r'^#define\s+ZPEA_ATTACK_FRAMES\s+(\d+)', _pea, re.M)
if not _pea_frames:
    sys.exit('Missing ZPEA_ATTACK_FRAMES definition')
catalog += _pea.replace('ZPEA_ATTACK_FRAMES', _pea_frames.group(1))

clip_frames = {}
for name, count in re.findall(r'\{\s*"((?:zombies|effects/ash)/[^\"]+\.png)",\s*(\d+),', catalog):
    count = int(count)
    if name in clip_frames and clip_frames[name] != count:
        sys.exit(f'Inconsistent clip frame count: {name}')
    clip_frames[name] = count
if not clip_frames:
    sys.exit('No sprite clips in zombie_sprites_data.h')
chunks = 0
normalized = 0
rel_paths = {}
for path, target in files:
    rel_paths[target.removeprefix('PVZH/assets/game/')] = path

# The renderer redirects these body clips as a set. Validate every page
# before building so an incomplete asset checkout cannot produce a blank body.
for action in ('Walk1', 'Walk2', 'Eat', 'Death1', 'Death2'):
    stem = f'ZombieNormal_{action}'
    frames = clip_frames[f'zombies/ZombieNormal/{stem}.png']
    for part in range((frames + 3) // 4):
        page = f'zombies/ZombieNormal/{stem}__part{part:03d}.png'
        if page not in rel_paths:
            sys.exit(f'Missing required zombie animation page: {page}')

_cell_cache = {}


def body_cell(rel, frames):
    """body 条的整数 cell = (帧宽, 高)。分层条必须缩到同一格。"""
    if rel in _cell_cache:
        return _cell_cache[rel]
    p = rel_paths.get(rel)
    cell = None
    if p is not None and frames > 0:
        with Image.open(p) as im:
            if im.width % frames == 0:
                cell = (im.width // frames, im.height)
    _cell_cache[rel] = cell
    return cell


def normalize_strip(img, frames, cell=None):
    """把「cell 不是整数」的条带逐帧重采样到整数 cell。

    为什么会有这种条带：分层烘焙器（bake_zombie_sprites.bake_armor /
    bake_zombie_layers）有时按 `ow / frames` 的浮点 cell 缩放，落盘宽度
    就成了 `frames * 165.6 = 3809` 这种。运行时按 `tex_w / page_frames`
    取帧宽，多出来的 0.6 像素会被算进每一帧，越往后偏得越多 —— 表现出来
    就是「护甲和身体对不上」、图层发虚。

    cell 必须取**同目录 body 条**的格子，不能拿本层自己的宽度取整：165.6 四舍
    五入是 166，和 body 的 165 差 1，比原来还糟。拿到 cell 后再逐帧切（与 bake
    的 resize_strip 同一套取整规则）缩过去。返回 (新图, 是否改过)。
    """
    if frames <= 0:
        return img, False
    if cell is None:
        cell = (max(1, int(round(img.width / float(frames)))), img.height)
    fw, fh = cell
    if img.width == fw * frames and img.height == fh:
        return img, False
    src = img.convert('RGBA')
    out = Image.new('RGBA', (fw * frames, fh), (0, 0, 0, 0))
    f0 = src.width / float(frames)
    for i in range(frames):
        x0 = int(round(i * f0))
        x1 = max(x0 + 1, min(int(round((i + 1) * f0)), src.width))
        out.paste(src.crop((x0, 0, x1, src.height)).resize((fw, fh), Image.LANCZOS),
                  (i * fw, 0))
    return out, True


def copy_prebaked_page(path, destination):
    """Preserve an existing four-frame page; never interpret it as a strip.

    Armor suffix matching otherwise swallows '__partNNN' as part of the armor
    name, finds the full clip, and creates erroneous page-of-page derivatives.
    """
    if not re.search(r'__part[0-9]+\.png$', path.name):
        return False
    if path.stem.count('__part') != 1:
        raise ValueError(f'Nested sprite page is not a master resource: {path}')
    with Image.open(path) as image:
        w,h=image.size
        if not (0<w<=2048 and 0<h<=2048):
            raise ValueError(f'Invalid prebaked page size: {path} ({w}x{h})')
        image.verify()
    shutil.copyfile(path,destination)
    return True


for path, target in files:
    relative = target.removeprefix('PVZH/assets/game/')
    # v137：分层条带与 body 条共用同一个 cell / 帧数 / 帧序，必须一起切成
    # 4 帧一页，否则 png_sprite_page_aligned 找 <stem>__nohead__partNNN.png
    # 时永远 miss，层一个都显示不出来。碎片图（<Folder>__head*.png）去掉
    # 后缀后不在 catalog 里，会自然落到下面的「原样复制」分支。
    base = re.sub(
        r'__(?:armor_[^/]+|shield(?:_front)?|noimp|nohead|planthead|'
        r'head(?:_grossout)?|mustache|water|arm_front)(?=\.png$)',
        '', relative)
    # v199：灰烬帧条在 effects/ash/ 下，也要参与拆页；其余 effects 资源
    # （ice / pool / portal / explosion…）没登记帧数，自然落到原样复制。
    frames = clip_frames.get(relative, clip_frames.get(base))
    destination = temporary / target.removeprefix('PVZH/')
    destination.parent.mkdir(parents=True, exist_ok=True)
    if copy_prebaked_page(path,destination):
        continue
    if frames:
        cell = body_cell(base, frames) if base != relative else None
        with Image.open(path) as raw:
            img, fixed = normalize_strip(raw, frames, cell)
            if fixed:
                normalized += 1
                if normalized <= 40:
                    print('NORM %s %dx%d -> %d 帧 x %d' % (relative, raw.width, raw.height,
                                                           frames, img.width // frames))
            if img.width % frames:
                sys.exit(f'Sprite sheet width does not match frame count: {path}')
            width = img.width // frames
            if width <= 0 or width * 4 > 2048 or img.height > 2048:
                sys.exit(f'Sprite page exceeds 2048 pixels: {path} ({width}x{img.height})')
            for first in range(0, frames, 4):
                count = min(4, frames-first)
                page = img.crop((first*width, 0, (first+count)*width, img.height))
                page_name = destination.with_name(destination.stem + f'__part{first//4:03d}.png')
                page.save(page_name, format='PNG', compress_level=3)
                with Image.open(page_name) as check:
                    check.verify()
                chunks += 1
    else:
        shutil.copyfile(path, destination)
(temporary / 'DATA_PACK_VERSION.txt').write_text('PVZH animation data pack v2: four-frame PNG pages\n', encoding='ascii')
backup = staging / 'previous'


def _replace_output():
    """正常路径：整目录 rename（原子、最省时间）。"""
    if output.exists():
        output.rename(backup)
    try:
        temporary.rename(output)
    except Exception:
        if backup.exists() and not output.exists():
            backup.rename(output)
        raise
    if backup.exists():
        shutil.rmtree(backup)


def _sync_in_place():
    """SMB/NAS 兜底：这类共享盘上**目录 rename 会被拒绝**（WinError 5），
    而文件级写入是允许的。于是逐文件覆盖，再剪掉「新包里已经没有」的旧文件。

    2026-11-10 在本仓库的 \\\\192.168.3.10\\NAS 上打包时踩到过：14 分钟的
    构建全部成功，最后一步 `output.rename(backup)` 抛 PermissionError，
    包里一个新文件都没换上，只留下一地 staging。

    只删 output 内部、且新包里不存在的**文件**；不碰目录外的任何东西，
    也不递归删目录（空目录留着无害）。"""
    copied = pruned = 0
    for root, _dirs, names in os.walk(temporary):
        rel = Path(root).relative_to(temporary)
        (output / rel).mkdir(parents=True, exist_ok=True)
        for name in names:
            shutil.copyfile(Path(root) / name, output / rel / name)
            copied += 1
            if copied % 2000 == 0:      # 静默 10 分钟很容易被当成卡死
                print(f'  sync {copied} files ...', flush=True)
    for root, _dirs, names in os.walk(output):
        rel = Path(root).relative_to(output)
        if (temporary / rel).exists():
            continue
        for name in names:
            os.remove(Path(root) / name)
            pruned += 1
    print(f'WARN: 目录 rename 不可用，已逐文件同步到 {output} '
          f'({copied} 覆盖, {pruned} 剪枝)', flush=True)


def _cleanup_staging():
    """收尾只做「尽力而为」：删不掉 staging 不该让整包构建看起来失败。

    2026-11-11 这次就是同步全部成功（18985 个文件、逐字节一致），最后
    `shutil.rmtree(temporary)` 在 SMB 上被杀掉，脚本以 1 退出、日志也没有
    结尾那行「Data folder:」，看起来像打包失败。改成 OSError/超时都吞掉、
    打印一句提示即可；残留目录留在 vpk/ 里，下次打包前手动清也行。"""
    for path in (temporary, staging):
        try:
            if path.is_dir():
                shutil.rmtree(path)
        except OSError as exc:
            print(f'NOTE: 清理 {path} 失败（{exc}），可手动删除', flush=True)


try:
    _replace_output()
except OSError as exc:
    print(f'WARN: 换包失败（{exc}），退回逐文件同步', flush=True)
    if not output.exists() and backup.exists():
        backup.rename(output)
    _sync_in_place()
_cleanup_staging()
print(f'Data folder: {output} ({len(files)} source files, {chunks} PNG pages, '
      f'{normalized} normalised)', flush=True)
