"""Inspect shop Custom entries against the original PCK; never changes assets.

Example: PYTHONPATH=tools python -m pvztool.animation.audit_shop_custom
         --shop native/src/orig/td_shop_config.h --output work/custom_audit.json
"""
import argparse
import json
import re
from pathlib import Path
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pck', default=a.DEFAULT_PCK)
    parser.add_argument('--shop', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    text = args.shop.read_text(encoding='utf-8')
    products = re.findall(r'\{(\d+),(\d+),\d+,"Custom","([^"]+)"', text)
    pck = a.Pck(str(args.pck))
    rows = []
    for page, slot, key in products:
        row = {'page': int(page), 'slot': int(slot), 'key': key}
        configs = [e for e in pck.entries if e['path'].endswith('/Config/' + key + '.res')
                   and '/Anime/Character/Plant/' in e['path']]
        if len(configs) != 1:
            row['error'] = 'expected one config, found %d' % len(configs)
            rows.append(row); continue
        config = configs[0]
        props = a.parse_res(pck.read(config))
        character = config['path'].split('/Custom/Config/')[0].rsplit('/', 1)[-1]
        row.update(character=character, config=config['path'], custom_name=props.get('customName'),
                   open_layers=props.get('animeFliterOpen', '').split('&'),
                   close_layers=props.get('animeFliterClose', '').split('&'))
        resources = [e for e in pck.entries if '/adobe_animate/Asset/Anime/Character/Plant/' in e['path']
                     and e['path'].endswith('/' + character + '.res')]
        scenes = [e for e in pck.entries if '/gameplay/Asset/Anime/Character/Plant/' in e['path']
                  and e['path'].endswith('/' + character + '.scn')]
        if len(resources) != 1 or len(scenes) != 1:
            row['error'] = 'animation=%d scenes=%d' % (len(resources), len(scenes))
        else:
            row.update(animation=resources[0]['path'], scene=scenes[0]['path'],
                       scene_nodes=len(scene_nodes(pck.read(scenes[0]))))
        rows.append(row)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
    print('products=%d config_or_scene_errors=%d multi_node=%d' %
          (len(rows), sum('error' in x for x in rows), sum(x.get('scene_nodes', 0) > 1 for x in rows)))


if __name__ == '__main__':
    main()
