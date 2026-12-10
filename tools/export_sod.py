# -*- coding: utf-8 -*-
"""导出裸地前院（FrontlawnEmpty）的草坪贴图。

原作机制（Asset/Config/Map/Frontlawn/Scene/Empty/TowerDefenseMapFrontlawnEmpty.tscn）：
  FrontlawnSod1Row  pos=(240.5, 265.5)  region=(0,0,770,126)  tex=FrontlawnSod1Row.png
  FrontlawnSod3Row  pos=(235, 150)       region=(0,0,771,354)  tex=FrontlawnSod3Row.png
  FrontlawnSod5Row  pos=(230.25, 50.25)  region=(230,50.5,777.5,535) tex=FrontlawnSod1Row.png

网格 gridBeginPos=(260,75) gridSize=(80,98)：
  Sod1Row 覆盖 y 265.5..391.5  -> 第 3 行（271..369）
  Sod3Row 覆盖 y 150..504      -> 第 2~4 行（173..465）

只导两张：1 行用 Sod1Row，3 行用 Sod3Row，5 行用 Sod3Row 上下各补 Sod1Row。
"""
import sys, os, json

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from ctex_dump import decode_ctex
from PIL import Image

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = 'native/assets/game'

# 原作 tscn 参数
SOD = {
    'sod1': {
        'tex': 'FrontlawnSod1Row',
        'pos': (240.5, 265.5),
        'region': (0.0, 0.0, 770.0, 126.0),
        'rows': (3,),          # 覆盖的行（1-based）
    },
    'sod3': {
        'tex': 'FrontlawnSod3Row',
        'pos': (235.0, 150.0),
        'region': (0.0, 0.0, 771.0, 354.0),
        'rows': (2, 3, 4),
    },
}


def find_ctex(rows, base):
    for r in rows:
        b = r['path'].split('/')[-1]
        if not b.endswith('.ctex'):
            continue
        if b.split('.png-')[0].split('.jpg-')[0] == base:
            return r
    return None


def main():
    p = Pck(PCK)
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))
    for key, cfg in SOD.items():
        e = find_ctex(rows, cfg['tex'])
        if not e:
            print('MISSING', cfg['tex'])
            continue
        img, meta = decode_ctex(p.read(e))
        img = img.convert('RGBA')
        x, y, w, h = [int(round(v)) for v in cfg['region']]
        crop = img.crop((x, y, x + w, y + h))
        out = os.path.join(OUT, key + '.png')
        crop.save(out)
        print('%-6s %-22s crop=%s -> %s (%d bytes)'
              % (key, cfg['tex'], (x, y, w, h), out, os.path.getsize(out)))

    # 5 行用的组合图：Sod1Row + Sod3Row + Sod1Row
    # 原作 5 行是单独一张 region=(230,50.5,777.5,535) 的 Sod1Row 图（把 1 行图拉高），
    # 这里改用更合理的拼法：上面一行 + 中间三行 + 下面一行
    e1 = find_ctex(rows, 'FrontlawnSod1Row')
    e3 = find_ctex(rows, 'FrontlawnSod3Row')
    if e1 and e3:
        im1, _ = decode_ctex(p.read(e1))
        im1 = im1.convert('RGBA').crop((0, 0, 770, 126))
        im3, _ = decode_ctex(p.read(e3))
        im3 = im3.convert('RGBA').crop((0, 0, 771, 354))
        # 以 Sod3Row 为中心，上下各贴一条 Sod1Row
        W = max(im1.width, im3.width)
        H = im1.height + im3.height + im1.height
        canvas = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        canvas.alpha_composite(im1, ((W - im1.width) // 2, 0))
        canvas.alpha_composite(im3, ((W - im3.width) // 2, im1.height))
        canvas.alpha_composite(im1, ((W - im1.width) // 2, im1.height + im3.height))
        out = os.path.join(OUT, 'sod5.png')
        canvas.save(out)
        print('sod5   组合 1+3+1 -> %s (%d bytes)' % (out, os.path.getsize(out)))


if __name__ == '__main__':
    main()
