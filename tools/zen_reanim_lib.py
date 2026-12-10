#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""原版 PvZ reanim 解析/复现（禅境花园动画用；只读原版 Resources/reanim）。

复现 Sexy.TodLib/Reanimator.cpp 的语义：
  * 每帧缺省字段承袭前一帧（ReanimationFillInMissingData），初值 x=y=skew=0, scale=1, frame=0, alpha=1, image=None
  * 变换 = 平移 -> 旋转/斜切(kx/ky 为角度，两轴可不等) -> 缩放，枢轴是图像**左上角**
    （DrawTrack 的 A*T(w/2,h/2) 与 BltMatrix 的居中四边形相消，得 p_out = A*p + (x,y)）
  * 轨道按文件顺序绘制（后面的压在上面）
  * 图层 = SetFramesForLayer：从该轨道首个非空白帧到最后一个非空白帧（f=-1 视为空白）
  * mAnimRate 默认等于 fps；Update 里 mAnimTime += dt*rate/frameCount，即 rate ≈ 每秒帧数
"""
import os, re, json, math
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
REANIM_DIR = r'N:\project\pvzHE_psv\pvz原版、杂交版github代码参考\ports\PVZ-XPLAT-main\Resources\reanim'

def norm(s):
    return re.sub(r'[^a-z0-9]', '', s.lower())

_IMG_INDEX = None
def img_index():
    global _IMG_INDEX
    if _IMG_INDEX is None:
        files = [f for f in os.listdir(REANIM_DIR) if f.lower().endswith('.png')]
        _IMG_INDEX = {norm(os.path.splitext(f)[0]): f for f in files}
    return _IMG_INDEX

def image_file(reanim_name):
    key = norm(reanim_name.replace('IMAGE_REANIM_', ''))
    f = img_index().get(key)
    if f is None:
        raise KeyError('未找到图像: %s' % reanim_name)
    return os.path.join(REANIM_DIR, f)

class Track:
    def __init__(self, name, frames):
        self.name = name
        self.frames = frames      # list[dict] 原始标签
        self.resolved = []        # 承袭后的完整变换
    def resolve(self):
        px = py = pkx = pky = 0.0
        psx = psy = 1.0
        pf = 0.0
        pa = 1.0
        pimg = None
        for d in self.frames:
            px = d.get('x', px); py = d.get('y', py)
            pkx = d.get('kx', pkx); pky = d.get('ky', pky)
            psx = d.get('sx', psx); psy = d.get('sy', psy)
            pf = d.get('f', pf)
            pa = d.get('a', pa)
            if 'i' in d:
                pimg = d['i']
            self.resolved.append(dict(x=px, y=py, kx=pkx, ky=pky, sx=psx, sy=psy,
                                      f=pf, a=pa, img=pimg))
        return self

def load(name):
    raw = open(os.path.join(REANIM_DIR, name + '.reanim'), encoding='utf-8').read()
    fps = int(re.search(r'<fps>(\d+)</fps>', raw).group(1))
    tracks = []
    for m in re.finditer(r'<track>\s*<name>([^<]+)</name>(.*?)</track>', raw, re.S):
        tname, body = m.group(1), m.group(2)
        frames = []
        for t in re.finditer(r'<t>(.*?)</t>', body, re.S):
            f = t.group(1)
            d = {}
            for tag in ('x', 'y', 'sx', 'sy', 'kx', 'ky', 'a', 'f'):
                mm = re.search(r'<%s>(-?[\d.]+)</%s>' % (tag, tag), f)
                if mm:
                    d[tag] = float(mm.group(1))
            mm = re.search(r'<i>([^<]+)</i>', f)
            if mm:
                d['i'] = mm.group(1)
            frames.append(d)
        tracks.append(Track(tname, frames).resolve())
    return dict(name=name, fps=fps, tracks=tracks, total=max(len(t.frames) for t in tracks))

def layer_range(reanim, track_name):
    """SetFramesForLayer 的帧窗口：首个非空白帧 .. 最后一个非空白帧。

    注意「空白」只看 mFrame 是否 <0，与是否有图像无关：anim_* 这类标记轨道
    自始至终没有图像，只靠 f=-1 标记区间，GetFramesForLayer 用的正是它。
    """
    for i, t in enumerate(reanim['tracks']):
        if t.name.lower() == track_name.lower():
            live = [j for j, d in enumerate(t.resolved) if d['f'] >= 0]
            if not live:
                return (0, 1, i)
            return (live[0], live[-1] - live[0] + 1, i)
    raise KeyError(track_name)

def render_frame(reanim, fi, size=(420, 420), origin=None):
    ox, oy = origin if origin else (size[0] // 2, size[1] // 2)
    canvas = Image.new('RGBA', size, (0, 0, 0, 0))
    for t in reanim['tracks']:
        d = t.resolved[fi]
        if d['img'] is None or d['f'] < 0:
            continue
        im = Image.open(image_file(d['img'])).convert('RGBA')
        cel = int(round(d['f']))
        if cel:
            cw = im.height
            im = im.crop((cel * cw, 0, (cel + 1) * cw, im.height))
        if d['a'] < 0.999:
            a = im.getchannel('A').point(lambda v, aa=d['a']: int(v * aa))
            im.putalpha(a)

        # MatrixFromTransform（Sexy 列向量约定）：线性部分 M
        kx, ky = math.radians(d['kx']), math.radians(d['ky'])
        m00, m01 = math.cos(kx) * d['sx'], -math.sin(ky) * d['sy']
        m10, m11 = math.sin(kx) * d['sx'], math.cos(ky) * d['sy']
        w, h = im.width, im.height
        # DrawTrack: p_out = A*p + t，四边形取 (0,0)-(w,h)（等价于以图像左上角为枢轴）
        tx, ty = ox + d['x'], oy + d['y']

        if abs(m01) < 1e-6 and abs(m10) < 1e-6 and m00 > 0 and m11 > 0:
            im2 = im.resize((max(1, int(round(w * m00))), max(1, int(round(h * m11)))), Image.BICUBIC)
            canvas.alpha_composite(im2, (int(round(tx)), int(round(ty))))
            continue

        # 通用仿射：先求源图四角正向映射的包围盒，再用逆矩阵做 PIL AFFINE 采样
        corners = ((0.0, 0.0), (w, 0.0), (0.0, h), (w, h))
        pts = [(m00 * cx + m01 * cy + tx, m10 * cx + m11 * cy + ty) for cx, cy in corners]
        x0 = int(math.floor(min(p[0] for p in pts)))
        y0 = int(math.floor(min(p[1] for p in pts)))
        x1 = int(math.ceil(max(p[0] for p in pts)))
        y1 = int(math.ceil(max(p[1] for p in pts)))
        ow, oh = max(1, x1 - x0), max(1, y1 - y0)
        det = m00 * m11 - m01 * m10
        if abs(det) < 1e-9:
            continue
        i00, i01 = m11 / det, -m01 / det
        i10, i11 = -m10 / det, m00 / det
        # 输出像素 (u,v) -> 源坐标：M^-1 * ((u+x0, v+y0) - t)
        c0 = i00 * (x0 - tx) + i01 * (y0 - ty)
        c1 = i10 * (x0 - tx) + i11 * (y0 - ty)
        warped = im.transform((ow, oh), Image.AFFINE, (i00, i01, c0, i10, i11, c1),
                              resample=Image.BICUBIC)
        canvas.alpha_composite(warped, (x0, y0))
    return canvas

def contact_sheet(reanim, start, count, out, cols=8, scale=1.0, bg=(24, 24, 28, 255), label=True):
    from PIL import ImageDraw
    frames = [render_frame(reanim, i) for i in range(start, start + count)]
    # 统一裁切：所有帧的并集
    box = None
    for f in frames:
        b = f.getbbox()
        if b is None:
            continue
        box = b if box is None else (min(box[0], b[0]), min(box[1], b[1]),
                                     max(box[2], b[2]), max(box[3], b[3]))
    if box is None:
        box = (0, 0, 1, 1)
    pad = 4
    box = (box[0] - pad, box[1] - pad, box[2] + pad, box[3] + pad)
    cw, ch = box[2] - box[0], box[3] - box[1]
    if scale != 1.0:
        cw, ch = int(cw * scale), int(ch * scale)
    rows = (len(frames) + cols - 1) // cols
    lab = 14 if label else 0
    sheet = Image.new('RGBA', (cols * cw, rows * (ch + lab)), bg)
    d = ImageDraw.Draw(sheet)
    for i, f in enumerate(frames):
        c = f.crop(box)
        if scale != 1.0:
            c = c.resize((cw, ch), Image.LANCZOS)
        x = (i % cols) * cw
        y = (i // cols) * (ch + lab)
        sheet.alpha_composite(c, (x, y))
        if label:
            d.text((x + 3, y + ch + 1), '#%d' % (start + i), fill=(150, 200, 255, 255))
    sheet.save(out)
    return out, (cw, ch)

def seq_strip(reanim, start, count, out, bg=(0, 0, 0, 0)):
    frames = [render_frame(reanim, i) for i in range(start, start + count)]
    box = None
    for f in frames:
        b = f.getbbox()
        if b is None:
            continue
        box = b if box is None else (min(box[0], b[0]), min(box[1], b[1]),
                                     max(box[2], b[2]), max(box[3], b[3]))
    cw, ch = box[2] - box[0], box[3] - box[1]
    strip = Image.new('RGBA', (cw * len(frames), ch), bg)
    for i, f in enumerate(frames):
        strip.alpha_composite(f.crop(box), (i * cw, 0))
    strip.save(out)
    return out, (cw, ch)
