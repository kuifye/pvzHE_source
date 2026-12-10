#!/usr/bin/env python3
"""从杂交版 game.pck 生成 native/ 用的游戏素材（可复现）。

产物（native/assets/game/）:
  bg.png              960x544   草坪背景
  zombie_walk.png     8 帧横排，每帧 96x120（脚底对齐）
  mower.png           80x64
  pea.png             24x24
  snowpea.png         24x24
  plant_*.png         88x88     各类植物（等比缩放，底部居中不裁剪）
  icon0/pic0/livearea 直接复用能装的参照包

用法: python tools/build_assets.py
"""
import sys, os, io
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from ctex_dump import decode_ctex
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
OUT = os.path.join(ROOT, 'native/assets/game')
REF = os.path.join(ROOT, 'pvz2参考/pvz2-vita-latest (1).vpk')

# 需要导出的单图（按文件名前缀匹配 pck 内的 ctex）
SINGLES = {
    'MowerDefault': 'mower.png',
    'ProjectilePea': 'pea.png',
    'ProjectileSnowPea': 'snowpea.png',
    'Wallnut_bodyV1': 'plant_wallnut.png',
    'WallnutShooter': 'plant_nutshooter.png',
    'FireTallnut_body': 'plant_firewallnut.png',
    'GarlicTallnut_body': 'plant_garlicnut.png',
    'GuardNut_body': 'plant_guardnut.png',
    'MagicStoneNut_body': 'plant_magicnut.png',
}

ZOMBIE = 'ZombieNormalRasterComposite'
FRAME_W, FRAME_H = 105, 134      # 实测网格: 32 列 x 9 行 = 288 帧 (3360x1206)
FRAME_COLS = 32
WALK_FRAMES = 32                 # 第一行整行 32 帧
OUT_W, OUT_H = 96, 120           # 输出单帧尺寸（宽度由比例算出）

# v180：大波 / 终波横幅字幕（原图原尺寸导出，不带缩放）。
# 运行时由 battle_render.c 走 png_sprite_page("effects/battle_word/<name>.png") 取用；
# 喂给 960x544 屏时按字高 100px 等比放大。贴图自带黑描边，直接可读。
# v230：开场三连字同样来自 Asset/Texture/GUI/General/BattleWord/，
# 300x133 红色美术字（自带黑描边 + 透明留白），由 scene_pick.c 的
# phase==4 走同一个页缓存绘制。原尺寸导出，缩放全部留给运行期。
BATTLE_WORD = {
    'BattleApproching': 'effects/battle_word/BattleApproching.png',  # 一大群僵尸即将来袭！
    'BattleFinalWave':  'effects/battle_word/BattleFinalWave.png',   # 最后一波攻势
    'BattleStartReady': 'effects/battle_word/BattleStartReady.png',  # 准备…
    'BattleStartSet':   'effects/battle_word/BattleStartSet.png',    # 好…
    'BattleStartPlant': 'effects/battle_word/BattleStartPlant.png',  # 开始！
}


def fit(im, box_w, box_h):
    """等比缩放到 box 内，返回新图（保持透明）"""
    w, h = im.size
    s = min(box_w / w, box_h / h)
    return im.resize((max(1, int(w * s)), max(1, int(h * s))), Image.LANCZOS)


def trim(im):
    bb = im.getchannel('A').getbbox()
    return im.crop(bb) if bb else im


def export_battle_word(p):
    """导出 BATTLE_WORD 表里的全部字幕贴图（单独扫一遍 pck 索引）。

    主循环命中 ZOMBIE 就 break，可能漏掉排在其后的贴图，所以这里独立走一次。
    `--battle-word-only` 只调本函数，不重建 bg / 单图 / 僵尸帧 / sce_sys，
    避免为了三张字把别的资产覆盖掉。
    """
    done = set()
    for e in p.entries:
        if not e['path'].endswith('.ctex'):
            continue
        stem = os.path.basename(e['path']).split('.png-')[0].split('.jpg-')[0].replace('.s3tc', '')
        if stem not in BATTLE_WORD or stem in done:
            continue
        try:
            img, meta = decode_ctex(p.read(e))
        except Exception as ex:
            print('[skip] %-22s %s' % (stem, ex))
            continue
        dst = os.path.join(OUT, BATTLE_WORD[stem])
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        img.convert('RGBA').save(dst)
        done.add(stem)
        print('[out] %-22s %dx%d  (battle word)' % (BATTLE_WORD[stem], meta['w'], meta['h']))
    for stem in BATTLE_WORD:
        if stem not in done:
            print('[warn] 未在 pck 中找到字幕贴图: %s' % stem)
    return done


def main():
    # v230：只重导开场/横幅字幕，不动其它资产。
    if '--battle-word-only' in sys.argv:
        p = Pck(PCK)
        export_battle_word(p)
        p.close()
        return
    os.makedirs(OUT, exist_ok=True)
    p = Pck(PCK)
    got = {}

    for e in p.entries:
        if not e['path'].endswith('.ctex'):
            continue
        stem = os.path.basename(e['path']).split('.png-')[0].split('.jpg-')[0].replace('.s3tc', '')
        if stem in SINGLES and stem not in got:
            try:
                img, meta = decode_ctex(p.read(e))
                got[stem] = img.convert('RGBA')
                print('[ok] %-24s %dx%d' % (stem, meta['w'], meta['h']))
            except Exception as ex:
                print('[skip] %-22s %s' % (stem, ex))
        if stem == ZOMBIE and ZOMBIE not in got:
            img, meta = decode_ctex(p.read(e))
            got[ZOMBIE] = img.convert('RGBA')
            print('[ok] %-24s %dx%d (composite)' % (ZOMBIE, meta['w'], meta['h']))
            break

    # ---- 背景 ----
    bg = got.get('FrontlawnSuperBig')
    if bg is None:
        for e in p.entries:
            if 'FrontlawnSuperBig' in e['path'] and e['path'].endswith('.ctex'):
                bg, _ = decode_ctex(p.read(e))
                bg = bg.convert('RGBA')
                break
    bg.resize((960, 544), Image.LANCZOS).save(os.path.join(OUT, 'bg.png'))
    print('[out] bg.png 960x544')

    # ---- 单图 ----
    for stem, fname in SINGLES.items():
        if stem not in got:
            continue
        im = got[stem]
        box = (80, 64) if stem == 'MowerDefault' else \
              (24, 24) if stem.startswith('Projectile') else (88, 88)
        fit(im, *box).save(os.path.join(OUT, fname))
        print('[out] %-22s %s' % (fname, fit(im, *box).size))

    # ---- 字幕贴图（v180 横幅 + v230 开场三连字，原尺寸导出，不缩放）----
    export_battle_word(p)

    # ---- 僵尸走路帧（与原件一致：整帧网格，不逐帧裁边、不逐帧缩放）----
    comp = got.get(ZOMBIE)
    if comp:
        rows_total = comp.height // FRAME_H
        frames = []
        for i in range(WALK_FRAMES):
            x = i * FRAME_W
            cell = comp.crop((x, 0, x + FRAME_W, FRAME_H))
            frames.append(cell)
        scale = float(OUT_H) / FRAME_H
        fw = int(FRAME_W * scale)
        strip = Image.new("RGBA", (fw * len(frames), OUT_H), (0, 0, 0, 0))
        for i, cell in enumerate(frames):
            strip.paste(cell.resize((fw, OUT_H), Image.LANCZOS), (i * fw, 0))
        strip.save(os.path.join(OUT, "zombie_walk.png"))
        print("[out] zombie_walk.png %dx%d (%d frames, %d rows in sheet)" % (strip.width, strip.height, len(frames), rows_total))

    # ---- sce_sys 素材（复用参照包，colortype=3 实测可过）----
    import zipfile
    z = zipfile.ZipFile(REF)
    for n in ['sce_sys/icon0.png', 'sce_sys/pic0.png',
              'sce_sys/livearea/contents/bg.png',
              'sce_sys/livearea/contents/startup.png',
              'sce_sys/livearea/contents/template.xml']:
        dst = os.path.join(ROOT, 'native/assets', n)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'wb').write(z.read(n))
    print('[out] sce_sys/* (from reference vpk)')
    p.close()


if __name__ == '__main__':
    main()
