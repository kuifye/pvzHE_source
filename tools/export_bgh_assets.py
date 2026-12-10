#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v159 宝石迷阵：从三份原作资源导出美术（可重跑，幂等）。

用户 2026-11-09 的连续要求：
    「要用已经有的素材」
    「从 pck 里再抽原版资源，可以用已有的渲染 tool 导出」
    「再找一份原版 PVZ 的资源包把第 1 项补齐，还有一个地方也有资源，
      原版，而不是杂交版的逆向，你也可以去找」

三条来源
--------
A) resources/hybrid_game/*.pck —— 杂交版 pck（第一批 10 张）
   - 静态贴图：pck_tool + ctex_dump 解 Godot .ctex
   - 动画贴图：调用工程已有渲染管线
         python tools/pvz.py animation extract char MagicFlash --out <tmp>
     从 pck 内 AdobeAnimate .res + s3tc.ctexarray 还原逐帧 PNG
     （就是给气球僵尸烘 Pop 动画的那套 tool）

B) pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/Resources/images/
   —— 原版 PVZ 逆向仓库自带的**原版**图片（本批主源）
   - seeds.png            450x70 / 9 格：cel1 升级卡底、cel3 清坑、cel4 洗牌
   - packet_plants.png    650x70 / 13 格：cel3 高坚果
   - crater.png           180x61 / 2 格：cel1 是 Beghouled 弹坑本体
   - Beghouled_Twist_overlay.png 177x177：Twist 2x2 旋转指示
   依据 Resources/properties/resources.xml（SEEDS cols=9、PACKET_PLANTS
   cols=13、CRATER cols=2、BEGHOULED_TWIST_OVERLAY）与反编译源码：
     SeedPacket.cpp:285-292   aPacketBackground: CRATER=3, SHUFFLE=4,
                              IsUpgrade=1, 普通=2
     SeedPacket.cpp:204-236   PACKET_PLANTS cel3 = SEED_TALLNUT
     Challenge.cpp:2355       DrawImageCel(IMAGE_CRATER, ..., 1, 0)
     Challenge.cpp:2372       IMAGE_BEGHOULED_TWIST_OVERLAY 旋转绘制

C) pvz原版、杂交版github代码参考/另一个版本的杂交版exe/main.pak
   —— 另一份 SexyApp PAK（magic 0xBAC04AC0，整包 XOR 0xF7），3669 条，
   内含同样的 images/seeds.png、crater.png、Beghouled_Twist_overlay.png、
   packet_plants.png。仅用于交叉校验，不落地：
     crater.png / Beghouled_Twist_overlay.png / SeedPacket_Larger.png /
     crater_fading.png 与 B **字节完全一致**，证明 B 是原版真图；
     seeds.png（cel1 变橙）、packet_plants.png（19 格）在 C 里是杂交版
     改造版，故主源取 B，不用 C 的版本。

⚠️ 原版**没有**独立的 5 张商店按钮 PNG：商店本来就是 seeds.png 的
   9 格种子卡。所以「补齐第 1 项」= 按源码的真实结构切出原版卡面：
   洗牌 / 清坑自带图案，三项升级共用紫色升级卡底 + 植物小图。

产物：native/assets/game/bgh/*.png（16 张）
注册：native/src/rendering/render.h 的 S_BGH_* / render.c 的 DEFS
打包：native/CMakeLists.txt 的 BGH_UI_PNGS glob
保险：native/build.sh 出包前检查缺图才自动重导

用法：python3 tools/export_bgh_assets.py
"""
from __future__ import annotations

import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))

from pck_tool import Pck            # noqa: E402
from ctex_dump import decode_ctex   # noqa: E402
from PIL import Image              # noqa: E402

PCK = ROOT / 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = ROOT / 'native/assets/game/bgh'

REF = ROOT / 'pvz原版、杂交版github代码参考'
ORIG_IMAGES = REF / 'ports/PVZ-XPLAT-main/Resources/images'
ORIG_PAK = REF / '另一个版本的杂交版exe/main.pak'

# 按实际显示尺寸重采样（仍是原图，只是省 Vita 显存 / VPK 体积）：
#   木纹背景铺满 960x544；羊皮纸面板画成 420x220，486x364 足够。
RESIZE = {
    'bg_wood.png':     (960, 544),
    'panel_paper.png': (486, 364),
}

# 输出名 -> pck 内贴图前缀（.godot/imported/<name>-<md5>.ctex）
SINGLES = {
    'bg_wood.png':          'TryLevelBackground.png',
    'btn_brown.png':        'ButtonBrown.png',
    'btn_brown_down.png':   'ButtonDownBrown.png',
    'btn_purple.png':       'ButtonPurple.png',
    'btn_purple_small.png': 'ButtonSmallPurple.png',
    'price_tag.png':        'StorePriceTag.png',
    'panel_paper.png':      'DailyChallengeBG.png',
    'thumb_swap.png':       'MiniGames_LEVEL_A0501.png',
    'thumb_twist.png':      'MiniGames_LEVEL_A0502.png',
}

# 渲染管线产物：输出名 -> (资源名, clip 名, 输出帧条名, 单格目标边长)
# MagicFlash 原帧 232x233，运行时画在 76px 格子里，缩到 96 足够且省 2.3MB 显存。
RENDER_FX = (
    ('flash.png', 'MagicFlash', 'Fire', 'MagicFlash_Fire.png', 96),
)

# 原版图集切格：输出名 -> (源文件, 格宽, 格号)
# 三份图集都是单行横条，按 resources.xml 的 cols 等分即可。
ORIG_CELS = {
    'shop_upgrade.png': ('seeds.png',          9,  1),  # 紫色升级卡底
    'shop_crater.png':  ('seeds.png',          9,  3),  # 土坑（清坑）
    'shop_shuffle.png': ('seeds.png',          9,  4),  # 循环箭头（洗牌）
    'shop_tallnut.png': ('packet_plants.png', 13,  3),  # SEED_TALLNUT
    'crater.png':       ('crater.png',         2,  1),  # Beghouled 弹坑本体
}

# 原版整张贴图：输出名 -> 源文件名
ORIG_WHOLE = {
    'twist_overlay.png': 'Beghouled_Twist_overlay.png',
}

# 与第二份资源包交叉校验的条目（只对比，不落地）
PAK_CROSSCHECK = (
    'images/seeds.png',
    'images/packet_plants.png',
    'images/crater.png',
    'images/Beghouled_Twist_overlay.png',
    'images/SeedPacket_Larger.png',
    'images/crater_fading.png',
)


def find_ctex(pck: Pck, stem: str):
    """按 <name>-<md5>.ctex 的文件名前缀找导入后的贴图条目。"""
    prefix = stem.split('.')[0] + '-'
    for e in pck.entries:
        path = e['path']
        if not path.endswith('.ctex'):
            continue
        base = path.rsplit('/', 1)[-1]
        # .s3tc.ctex / .png-xxx.ctex / .jpg-xxx.ctex
        if base.startswith(prefix) or ('.' in base and
                                       base.split('.png-')[0].split('.jpg-')[0] == stem.split('.')[0]
                                       and base.startswith(stem.split('.')[0])):
            return e
    # 退一步：按文件名主体精确匹配（去掉哈希后缀）
    for e in pck.entries:
        path = e['path']
        if not path.endswith('.ctex'):
            continue
        base = path.rsplit('/', 1)[-1]
        plain = base.split('.png-')[0].split('.jpg-')[0]
        if plain == stem.split('.')[0]:
            return e
    return None


def export_singles(pck: Pck):
    OUT.mkdir(parents=True, exist_ok=True)
    for out_name, stem in SINGLES.items():
        e = find_ctex(pck, stem)
        if e is None:
            raise SystemExit('pck 内找不到贴图: %s' % stem)
        img, meta = decode_ctex(pck.read(e))
        img = img.convert('RGBA')
        if out_name in RESIZE and img.size != RESIZE[out_name]:
            img = img.resize(RESIZE[out_name], Image.LANCZOS)
        dst = OUT / out_name
        img.save(dst)
        print('  %-22s <- %-34s %s' % (out_name, stem, img.size))


def export_fx():
    """调用工程已有渲染管线（pck -> AdobeAnimate .res -> PNG 帧条）。"""
    if not RENDER_FX:
        return
    tmp = Path(tempfile.mkdtemp(prefix='bgh_fx_'))
    try:
        for out_name, char, clip, strip_name, cell_px in RENDER_FX:
            sub = tmp / char
            cmd = [sys.executable, str(ROOT / 'tools/pvz.py'),
                   'animation', 'extract', 'char', char,
                   '--pck', str(PCK), '--out', str(sub)]
            print('  [render] %s %s' % (char, clip))
            subprocess.run(cmd, check=True, cwd=str(ROOT),
                           stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
            src = sub / char / strip_name
            if not src.is_file():
                raise SystemExit('渲染管线没有产出 %s' % src)
            with Image.open(src) as im:
                img = im.convert('RGBA')
            manifest = sub / char / 'manifest.json'
            nframes = None
            if manifest.is_file():
                import json
                m = json.loads(manifest.read_text(encoding='utf-8'))
                nframes = m.get('clips', {}).get(clip, {}).get('frames')
            # 整条等比缩放到 nframes * cell_px x cell_px，保持帧边界对齐
            if nframes and cell_px:
                img = img.resize((nframes * cell_px, cell_px), Image.LANCZOS)
            dst = OUT / out_name
            img.save(dst)
            print('  %-22s <- %s/%s  %s  frames=%s' %
                  (out_name, char, clip, img.size, nframes))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def export_original():
    """从原版 PVZ 逆向仓库自带的 Resources/images 切出商店卡面与专用图。"""
    if not ORIG_IMAGES.is_dir():
        raise SystemExit('找不到原版图片目录: %s' % ORIG_IMAGES)
    OUT.mkdir(parents=True, exist_ok=True)
    cache = {}

    def atlas(name):
        if name not in cache:
            cache[name] = Image.open(ORIG_IMAGES / name).convert('RGBA')
        return cache[name]

    for out_name, (src, cols, cel) in ORIG_CELS.items():
        im = atlas(src)
        cw = im.width // cols
        if cw * cols != im.width:
            raise SystemExit('%s 宽度 %d 不能被 %d 整除' % (src, im.width, cols))
        if cel >= cols:
            raise SystemExit('%s 只有 %d 格，取不到 cel %d' % (src, cols, cel))
        piece = im.crop((cel * cw, 0, (cel + 1) * cw, im.height))
        piece.save(OUT / out_name)
        print('  %-22s <- %s cel%d/%d  %s' %
              (out_name, src, cel, cols, piece.size))

    for out_name, src in ORIG_WHOLE.items():
        p = ORIG_IMAGES / src
        if not p.is_file():
            raise SystemExit('找不到原版贴图: %s' % p)
        shutil.copyfile(p, OUT / out_name)
        print('  %-22s <- %s  %s' %
              (out_name, src, Image.open(p).size))


def verify_original_pak():
    """交叉校验第二份原版资源包（SexyApp PAK / XOR 0xF7），只读不落地。

    目录格式见 PakInterface.cpp:153-205：
        magic u32, version u32,
        repeat: flags u8, nameWidth u8, name[nameWidth],
                srcSize i32, fileTime i64
    所有目录头连续排布，之后才是数据区（mStartPos 相对数据区起点）。
    """
    if not ORIG_PAK.is_file():
        print('  [warn] 第二份原版资源包不存在，跳过交叉校验: %s' % ORIG_PAK)
        return
    with open(ORIG_PAK, 'rb') as f:
        def rd(n):
            return bytes(b ^ 0xF7 for b in f.read(n))

        magic, ver = struct.unpack('<II', rd(8))
        if magic != 0xBAC04AC0 or ver != 0:
            print('  [warn] PAK 头不合法，跳过交叉校验')
            return
        off = 0
        entries = {}
        for _ in range(200000):
            b = rd(1)
            if not b or b[0] & 0x80:
                break
            nw = rd(1)[0]
            name = rd(nw).decode('latin1').replace('\\', '/')
            size = struct.unpack('<i', rd(4))[0]
            rd(8)  # fileTime
            entries[name] = (off, size)
            off += size
        data_start = f.tell()
        same = 0
        for name in PAK_CROSSCHECK:
            if name not in entries:
                print('  [warn] PAK 里没有 %s' % name)
                continue
            o, size = entries[name]
            f.seek(data_start + o)
            blob = rd(size)
            local = ORIG_IMAGES / name.rsplit('/', 1)[-1]
            ok = local.is_file() and local.read_bytes() == blob
            same += int(ok)
            print('  [xcheck] %-42s %s%s' %
                  (name, 'SAME' if ok else 'DIFF',
                   '' if ok else '  (杂交版改造版，主源取 XPLAT)'))
        print('  [xcheck] %d/%d 与 XPLAT 原版字节一致，entries=%d' %
              (same, len(PAK_CROSSCHECK), len(entries)))


def main():
    if not PCK.is_file():
        raise SystemExit('找不到 pck: %s' % PCK)
    print('pck : %s' % PCK)
    print('out : %s' % OUT)
    print('=== 1. 静态贴图（ctex 解码）===')
    pck = Pck(str(PCK))
    try:
        export_singles(pck)
    finally:
        pck.close()
    print('=== 2. 动画贴图（已有渲染管线）===')
    export_fx()
    print('=== 3. 原版 PVZ 商店卡面（XPLAT Resources/images）===')
    export_original()
    print('=== 4. 第二份原版资源包交叉校验（main.pak，只读）===')
    verify_original_pak()
    print('=== 完成，共 %d 个文件 ===' % len(list(OUT.glob('*.png'))))


if __name__ == '__main__':
    main()
