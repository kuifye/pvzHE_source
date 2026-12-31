"""Check that original shop textures used by the UI are in a built VPK."""
import argparse
import re
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('vpk', type=Path)
    args = parser.parse_args()
    source = (ROOT / 'native/src/scenes/scene_shop.c').read_text(encoding='utf-8')
    paths = set(re.findall(r'vita2d_load_PNG_file\("app0:([^"]+)"\)', source))
    # Homepage paths are generated from this explicit filename list at runtime.
    files = re.search(r'FILES\[7\]\s*=\s*\{([^}]+)\}', source)
    if not files:
        raise ValueError('shop homepage icon list not found')
    paths.update('assets/game/shop/' + name + '.png'
                 for name in re.findall(r'"([^"]+)"', files.group(1)))
    if not paths:
        raise ValueError('no shop texture paths found')
    with zipfile.ZipFile(args.vpk) as vpk:
        entries = set(vpk.namelist())
        missing = sorted(paths - entries)
        if missing:
            for name in missing:
                print('missing:', name, file=sys.stderr)
            raise SystemExit(1)
        for name in paths:
            if vpk.getinfo(name).file_size <= 0:
                raise ValueError('empty asset: ' + name)
    print(f'Verified {len(paths)} shop texture paths in {args.vpk}')


if __name__ == '__main__':
    main()
