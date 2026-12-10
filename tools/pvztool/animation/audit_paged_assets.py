"""Read-only validation of catalogued four-frame PNG pages in an external pack."""
import argparse
from pathlib import Path
import re
import sys
from PIL import Image
from pvztool.paths import ROOT

ZOMBIE = re.compile(r'\{\s*"(zombies/[^"\n]+\.png)",\s*(\d+),')
PLANT = re.compile(r'\{\s*"[^"\n]+",\s*"(plants_anim/[^"\n]+\.png)",\s*(\d+),')

def entries():
    result = {}
    for name in ('zombie_sprites_data.h', 'zombie_disco_extra.h', 'zombie_digger_extra.h'):
        for path, count in ZOMBIE.findall((ROOT/'native/src/animation'/name).read_text(encoding='utf-8')):
            count=int(count)
            if path in result and result[path] != count:
                raise ValueError(f'conflicting frame count: {path}')
            result[path]=count
    for path, count in PLANT.findall((ROOT/'native/src/animation/plant_idle_catalog.h').read_text(encoding='utf-8')):
        result[path]=int(count)
    # Special cases are selected directly by plant_sprite.c rather than catalog.
    result.update({'plants_anim/PeaShooterSingle/Idle.png':25,
                   'plants_anim/PeaShooterSingle/Fire.png':25,
                   'plants_anim/Gloompult/Fire.png':31,
                   'plants_anim/Gloompult/Attack.png':31})
    return result

def audit(assets, catalog):
    errors=[]
    pages=0
    for path, count in sorted(catalog.items()):
        if count < 1:
            errors.append(f'{path}: invalid frame count {count}')
            continue
        base=assets/path
        expected_size=None
        for index, first in enumerate(range(0,count,4)):
            page=base.with_name(base.stem+f'__part{index:03}.png')
            if not page.is_file():
                errors.append(f'missing {page}')
                continue
            try:
                with Image.open(page) as image:
                    width,height=image.size
                    image.verify()
                n=min(4,count-first)
                if width % n or width < n or height < 1 or width>2048 or height>2048:
                    errors.append(f'{page}: invalid {width}x{height} for {n} frames')
                    continue
                cell=(width//n,height)
                if expected_size is None: expected_size=cell
                elif cell!=expected_size: errors.append(f'{page}: cell {cell} != {expected_size}')
                pages+=1
            except (OSError,ValueError) as exc:
                errors.append(f'{page}: {exc}')
    return pages, errors

def audit_aligned_layers(assets, body, count, suffixes):
    """Check required layers against the base page's frame count and canvas."""
    errors=[]
    base=assets/body
    for first in range(0,count,4):
        index=first//4; n=min(4,count-first)
        body_page=base.with_name(base.stem+f'__part{index:03}.png')
        try:
            with Image.open(body_page) as im: body_size=im.size
        except OSError as exc:
            errors.append(f'{body_page}: {exc}'); continue
        if body_size[0] % n:
            errors.append(f'{body_page}: width not divisible by {n}'); continue
        for suffix in suffixes:
            layer=base.with_name(base.stem+f'__{suffix}__part{index:03}.png')
            try:
                with Image.open(layer) as im:
                    size=im.size
                    im.verify()
                if size!=body_size: errors.append(f'{layer}: {size} != body {body_size}')
            except OSError as exc:
                errors.append(f'{layer}: {exc}')
    return errors

NORMAL_WALK_LAYERS=(
    'shield','shield_front','armor_screendoor',
    'armor_cone','armor_cone_stage0','armor_cone_stage1','armor_cone_stage2',
    'armor_bucket','armor_bucket_stage0','armor_bucket_stage1','armor_bucket_stage2',
)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--assets',type=Path,required=True,help='PVZH/assets/game directory')
    args=parser.parse_args()
    catalog=entries()
    pages,errors=audit(args.assets,catalog)
    normal='zombies/ZombieNormal/ZombieNormal_Walk1.png'
    errors+=audit_aligned_layers(args.assets,normal,catalog[normal],NORMAL_WALK_LAYERS)
    print(f'catalog clips={len(catalog)} verified_pages={pages} errors={len(errors)}')
    for error in errors: print(error)
    return bool(errors)

if __name__=='__main__': sys.exit(main())
