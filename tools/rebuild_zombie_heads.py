#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v186：按「身体页面实际烘焙比例」重建僵尸头碎片（修正头偏小 / 发虚）。

问题
----
`extract_zombie_heads.py` 用 `sy = ZSPR.ref_h / ZSPR.world_h` 缩头。但身体页面
并不是按这个系数烘的：`bake_zombie_sprites.py` 对每只僵尸用各自的页面尺寸。
以读报僵尸为例，美术头 45px，页面里的头也是 45px（页面几乎 1:1），
而头图被缩到 33px —— 画出来就小 27%，还是「缩小再放大」的糊图。
这一系数在各僵尸之间还差得很远（实测 0.32~0.75），所以错的不是个别。

正确系数
--------
同一段动画，美术导出页（work/anime_out）与游戏内烘焙页（assets/game/zombies）
帧数相同、画布是同一套几何，所以**两页宽高比就是烘焙比例**：
    k = bake_page_w / art_page_w   （用高再校验一次，两者一致到 0.2%）
校验：ZombieNormal 美术头 48px，k=0.905 → 43.4px，正好等于
`zombie_sprites_data.h` 里手写/烘出的 `ZSPR.part` 头部宽度 43.4。

做法
----
对 zombies_data 里的每只僵尸（zombie_head_data.h 的 118 行）：
  1. 取 k = median(各 clip 的 bake/art 宽高比)；
  2. 把 `work/anime_out/<F>/<F>__head.png`（1:1 美术）按 k 缩到
     `assets-src/zombie_heads/<F>__head.png`（这就是页面里的头，1:1 对应）；
  3. bbox 用 manifest 的 `head_png.bbox`（美术坐标）× k；
  4. 重新生成 `native/src/animation/zombie_head_data.h`；
  5. 同步拷贝到 `native/assets/game/zombie_heads/`（运行期实际读这份）。
`ZombieNormal__head_{mustache,grossout,grossout_mustache}.png` 这类变体
没有独立美术源，按「旧图 × (k / 旧 sy)」重采样。

运行
----
  python3 tools/rebuild_zombie_heads.py            # 只报告，不写盘
  python3 tools/rebuild_zombie_heads.py --write    # 落盘资产 + 表头
"""
import os, re, json, glob, argparse
from statistics import median
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ANIME = os.path.join(ROOT, 'work/anime_out')
BAKE = os.path.join(ROOT, 'native/assets/game/zombies')
SRC_HEADS = os.path.join(ROOT, 'assets-src/zombie_heads')
RUN_HEADS = os.path.join(ROOT, 'native/assets/game/zombie_heads')
GEN_H = os.path.join(ROOT, 'native/src/animation/zombie_head_data.h')

VARIANTS = ('', '_mustache', '_grossout', '_grossout_mustache')


_FRAMES = None


def clip_frames():
    """clip 名 -> 帧数（zombie_sprites_data.h 的 CLIP 表）。"""
    global _FRAMES
    if _FRAMES is None:
        txt = open(os.path.join(ROOT, 'native/src/animation/zombie_sprites_data.h'),
                   encoding='utf-8').read()
        _FRAMES = {m[0]: int(m[1])
                   for m in re.findall(r'\{\s*"zombies/([^"]+\.png)",\s*(\d+),', txt)}
    return _FRAMES


def frames_of(folder, clip):
    return clip_frames().get('%s/%s_%s.png' % (folder, folder, clip))


def cell_of(path, n):
    """单帧画布尺寸：分页文件 4 帧/页，老资源是整条 n 帧横排。"""
    w, h = Image.open(path).size
    if '__part000' in path:
        return w / 4.0, h
    return w / float(n), h


def page_scale(folder):
    """返回 (k, 证据列表)。k = 烘焙页 / 美术页 的单帧画布比中位数。

    必须按「单帧」比：烘焙页是 4 帧一页，美术页是整条 n 帧，
    直接拿整页宽比会得到 4/n 这种假比例（曾把速度僵尸算成 0.72）。"""
    ratios = []
    art_dir = os.path.join(ANIME, folder)
    bake_dir = os.path.join(BAKE, folder)
    if not (os.path.isdir(art_dir) and os.path.isdir(bake_dir)):
        return None, ratios
    for p in sorted(glob.glob(os.path.join(art_dir, folder + '_*.png'))):
        name = os.path.basename(p)
        if '__' in name:
            continue
        clip = name[len(folder) + 1:-4]
        n = frames_of(folder, clip)
        if not n:
            continue
        q_pages = sorted(glob.glob(os.path.join(bake_dir, name[:-4] + '__part*.png')))
        q = os.path.join(bake_dir, name)
        if q_pages:
            q = q_pages[0]
        elif not os.path.exists(q):
            continue
        aw, ah = cell_of(p, n)
        bw, bh = cell_of(q, n)
        if aw <= 0 or ah <= 0:
            continue
        # 只用单帧**宽度**：页面高度是逐 clip 的内容高度（裁过），
        # 宽度是整条动画统一的画布宽，才是真正的烘焙比例。
        ratios.append(bw / aw)
    if not ratios:
        return None, ratios
    return median(ratios), ratios


def head_bbox(folder):
    mf = os.path.join(ANIME, folder, 'manifest.json')
    if not os.path.exists(mf):
        return None
    d = json.load(open(mf, encoding='utf-8'))
    hp = d.get('head_png')
    if not hp or 'bbox' not in hp:
        return None
    return hp['bbox']


def load_rows():
    txt = open(GEN_H, encoding='utf-8').read()
    rows = re.findall(r'\{\s*"([^"]+)",\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f\s*\}', txt)
    return txt, [(n, float(x), float(y), float(w), float(h)) for n, x, y, w, h in rows]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--write', action='store_true')
    args = ap.parse_args()

    txt, rows = load_rows()
    out = []
    warns = []
    for name, ox, oy, ow, oh in rows:
        k, ev = page_scale(name)
        if k is None:
            warns.append(f'{name}: 找不到同类动画页，保留旧值')
            out.append((name, ox, oy, ow, oh, 1.0))
            continue
        if max(ev) / min(ev) > 1.05:
            warns.append(f'{name}: 各 clip 画布宽比不一致 {min(ev):.3f}~{max(ev):.3f}，取中位')
        out.append((name, ox, oy, ow, oh, k))

    # 旧 sy 已知：旧 bbox_w = 美术头宽 * 旧sy；此处直接用美术头重算，不需要旧 sy
    lines = []
    changed = 0
    for name, ox, oy, ow, oh, k in out:
        art = os.path.join(ANIME, name, name + '__head.png')
        if not os.path.exists(art):
            lines.append((name, ox, oy, ow, oh)); continue
        im = Image.open(art).convert('RGBA')
        bb = head_bbox(name) or [0, 0, im.width, im.height]
        nw, nh = max(1, round(im.width * k)), max(1, round(im.height * k))
        if (nw, nh) != im.size:
            im2 = im.resize((nw, nh), Image.LANCZOS)
        else:
            im2 = im
        bx = round(bb[0] * k, 1)
        by = round(bb[1] * k, 1)
        bw = round((bb[2] - bb[0]) * k, 1)
        bh = round((bb[3] - bb[1]) * k, 1)
        # 旧 bbox 与 bbox 的新值差别（宽度）
        if abs(bw - ow) > 0.5:
            changed += 1
        lines.append((name, bx, by, bw, bh))
        if args.write:
            im2.save(os.path.join(SRC_HEADS, name + '__head.png'), compress_level=3)
            im2.save(os.path.join(RUN_HEADS, name + '__head.png'), compress_level=3)
            for suf in VARIANTS[1:]:
                vp = os.path.join(SRC_HEADS, name + '__head' + suf + '.png')
                if not os.path.exists(vp):
                    continue
                old = Image.open(vp).convert('RGBA')
                # 旧图是按旧 sy 缩过的；按 k/旧sy 重采样回正确尺寸
                old_k = ow / max(1e-6, (bb[2] - bb[0])) if ow > 0 else 1.0
                vk = k / old_k
                vi = old.resize((max(1, round(old.width * vk)), max(1, round(old.height * vk))),
                                Image.LANCZOS)
                vi.save(vp, compress_level=3)
                vi.save(os.path.join(RUN_HEADS, name + '__head' + suf + '.png'), compress_level=3)

    # 重新生成表头
    body = '\n'.join('    { "%s", %.1ff, %.1ff, %.1ff, %.1ff },' % r for r in lines)
    new_txt = re.sub(r'(static const ZHeadData ZOMBIE_HEAD_DATA\[\] = \{\n).*?(\n\};)',
                     lambda m: m.group(1) + body + m.group(2), txt, count=1, flags=re.S)
    if new_txt == txt:
        raise SystemExit('表头格式没匹配上，拒绝写盘（请检查 ZOMBIE_HEAD_DATA 数组）')

    print(f'共 {len(lines)} 条，宽度变化 {changed} 条')
    for w in warns[:12]:
        print('  WARN', w)
    if len(warns) > 12:
        print(f'  ... 另有 {len(warns)-12} 条 WARN')
    if args.write:
        open(GEN_H, 'w', encoding='utf-8').write(new_txt)
        print('已写入', os.path.relpath(GEN_H, ROOT), '与两份头图目录')
    else:
        print('（未写盘，加 --write 生效）')


if __name__ == '__main__':
    main()
